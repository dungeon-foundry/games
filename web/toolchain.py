"""Build the single-threaded love.js port and use the SDK's verified SDL ports."""
from hashlib import file_digest
import os
from pathlib import Path
import platform
import shutil
import subprocess
from tempfile import TemporaryDirectory

WEB = Path(__file__).resolve().parent
BUILD = WEB / "build"
SDK = BUILD / "install"
EM = SDK / "emscripten"
ENGINE = BUILD / "engine"
HOST = WEB / "host"
JOBS = str(min(os.cpu_count() or 1, 6))

# Emscripten 7.0.5. The release key and archive names come from emsdk.
RELEASE = "0c579737e35d4ae5609d3984dbda51ac113f7dff"
PLATFORMS = {
    ("Darwin", "arm64"): ("mac", "wasm-binaries-arm64.tar.xz",
                          "a62346f3b926c82133d6ffea9c82b79532e6ba26de3c3a99bc61dbeb74e3dbbc"),
    ("Linux", "x86_64"): ("linux", "wasm-binaries.tar.xz",
                          "7f9040402eddaa48a673ba1d4268a83b3271222fe6534d7d579f8607e715ebd0"),
}
MEGA = "3bc0b46670a2912c02c54c6977b9510e64e89023"
LOVE = "13cdb8b154befcd7a0730a625ddaea075e834210"
LINK = ["-sALLOW_MEMORY_GROWTH=1", "-sENVIRONMENT=web", "-sMODULARIZE=1",
        "-sEXPORT_NAME=Arcade", "-sEXPORTED_RUNTIME_METHODS=FS,ENV"]


def run(*command, **kwargs):
    subprocess.run(command, check=True, **kwargs)


def download(name, url, sha256):
    path = BUILD / "downloads" / name
    path.parent.mkdir(parents=True, exist_ok=True)

    def verified(file):
        with file.open("rb") as f:
            return file_digest(f, "sha256").hexdigest() == sha256

    if path.is_file() and verified(path):
        return path
    print(f"Downloading {name}", flush=True)
    with TemporaryDirectory(dir=path.parent) as tmp:
        candidate = Path(tmp) / name
        run("curl", "--fail", "--location", "--proto", "=https", "--silent", "--show-error",
            "--retry", "3", "--connect-timeout", "20", "--max-time", "600", "--output", candidate, url)
        if not verified(candidate):
            raise ValueError(f"{name} failed its SHA-256 check")
        candidate.replace(path)
    return path


def setup():
    os.chdir(WEB)
    (BUILD / "tmp").mkdir(parents=True, exist_ok=True)
    os.environ.update(TMPDIR=str(BUILD / "tmp"), EM_CONFIG=str(BUILD / "emscripten.cfg"),
                      EMCC_CORES=JOBS, PATH=f"{EM}{os.pathsep}{os.environ['PATH']}",
                      PLAYWRIGHT_BROWSERS_PATH=str(BUILD / "browsers"), npm_config_cache=str(BUILD / "npm"))
    system, name, digest = PLATFORMS[platform.system(), platform.machine()]
    archive = download(name, f"https://storage.googleapis.com/webassembly/emscripten-releases-builds/{system}/{RELEASE}/{name}", digest)
    if not (SDK / RELEASE).exists():
        run("tar", "-xf", archive, "-C", BUILD)
        (SDK / RELEASE).touch()
    (BUILD / "emscripten.cfg").write_text(
        f"LLVM_ROOT = '{SDK}/bin'\nBINARYEN_ROOT = '{SDK}'\nNODE_JS = '{shutil.which('node')}'\n")


def replace(file, old, new):
    text = file.read_text()
    if text.count(old) != 1:
        raise ValueError(f"Unexpected source in {file.name}")
    file.write_text(text.replace(old, new))


def love():
    mega = download("mega.tar.gz", f"https://codeload.github.com/Davidobot/megasource/tar.gz/{MEGA}",
                    "8abc47d91ade57b48cb61f68608e2f00e1448771e481d646be3a6bbd8b1508c3")
    love = download("love.tar.gz", f"https://codeload.github.com/alexjgriffith/love/tar.gz/{LOVE}",
                    "cca416c2a9f5010f92b7ef38c22c1d6cafd06dac464a9d1b7caacc7a3130c617")
    source = ENGINE / "love"
    target = BUILD / "love-build"
    # Keep upstream edits inside the disposable toolchain. Reconfigure when
    # these instructions change, and let CMake track the host header itself.
    marker = ENGINE / ".configured"
    if not marker.exists() or marker.stat().st_mtime < Path(__file__).stat().st_mtime:
        source.mkdir(parents=True, exist_ok=True)
        for archive, folder in [(mega, ENGINE), (love, source)]:
            run("tar", "-xf", archive, "-C", folder, "--strip-components=1")
        # Current emcc treats SHARED libraries as dynamically linked side modules.
        replace(ENGINE / "libs/lua-5.1.5/CMakeLists.txt", "add_library(lua51 SHARED", "add_library(lua51 STATIC")
        replace(ENGINE / "CMakeLists.txt", 'add_subdirectory("libs/mpg123-${MEGA_MPG123_VER}" ${CMAKE_BINARY_DIR}/mpg123)', '')
        replace(ENGINE / "CMakeLists.txt", "set(MEGA_MPEG123 mpg123)", "")
        cmake = source / "CMakeLists.txt"
        replace(cmake, "add_library(${LOVE_LIB_NAME} SHARED", "add_library(${LOVE_LIB_NAME} STATIC")
        # Replace the 2.0.0 link recipe and unload-only IDBFS shim.
        old = cmake.read_text()
        start = old.index("if(EMSCRIPTEN)\n    # add_definitions")
        end = old.index("set_target_properties(${LOVE_EXE_NAME}", start)
        cmake.write_text(old[:start] + f"""
target_compile_options(liblove PRIVATE --use-port=sdl2)
add_executable(love src/love.cpp)
target_include_directories(love PRIVATE "{HOST}")
target_compile_options(love PRIVATE --use-port=sdl2)
target_link_libraries(love liblove)
target_link_options(love PRIVATE --use-port=sdl2 -lopenal -sFULL_ES2=1 {' '.join(LINK)} --post-js "{HOST}/audio.js" -Wl,-Map=love.map)
set_property(TARGET love APPEND PROPERTY LINK_DEPENDS "{HOST}/audio.js")
""" + old[end:])
        src = source / "src"
        replace(src / "modules/data/Compressor.cpp", '#include "Compressor.h"', '#include <new>\n#include "Compressor.h"')
        replace(src / "love.cpp", "#include <emscripten.h>", '#include "love.hpp"')
        replace(src / "love.cpp", "luaL_openlibs(L);", "luaL_openlibs(L);\n    bindArcade(L);")
        for module in ["ENET", "LUASOCKET", "PHYSICS", "VIDEO"]:
            replace(src / "common/config.h", f"#\tdefine LOVE_ENABLE_{module}", "")
        # All four games generate PCM. Leave unused file codecs out of the
        # binary, including tracker playback and the optional WAVE reader.
        for codec in ("ModPlug", "Vorbis", "Wave", "FLAC"):
            replace(src / "modules/sound/lullaby/Sound.cpp", f"DecoderImplFor<{codec}Decoder>(),", "")
        # FreeType's WITH_* switches control package discovery. Keep the
        # parent's pinned zlib on both fresh and cached CMake runs.
        run("emcmake", "cmake", "-S", ENGINE, "-B", target, "-G", "Unix Makefiles",
            "-DWITH_ZLIB=OFF", "-DZLIB_LIBRARIES=zlibstatic",
            "-DWITH_PNG=OFF", "-DWITH_BZIP2=OFF", "-DWITH_HARFBUZZ=OFF",
            "-DCMAKE_POLICY_VERSION_MINIMUM=3.5", f"-DMEGA_LOVE={source}", "-DLOVE_JIT=OFF",
            "-DLOVEJS_COMPAT=ON", "-DLOVE_MPG123=OFF", "-DCMAKE_BUILD_TYPE=Release",
            f"-DCMAKE_C_FLAGS=-ffile-prefix-map={BUILD}=.",
            f"-DCMAKE_CXX_FLAGS=-fexceptions -ffile-prefix-map={BUILD}=.")
        marker.touch()
    run("cmake", "--build", target, "--target", "love", "-j", JOBS)
    return target / "love"
