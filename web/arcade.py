#!/usr/bin/env python3
"""Build a closed list of public files, then serve or exercise just that output."""
import argparse
from functools import partial
from http.server import SimpleHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
import re
import shutil
import struct
from tempfile import TemporaryDirectory
from threading import Thread
from urllib.parse import urlsplit
from zipfile import ZipFile, ZipInfo, ZIP_DEFLATED

import godot
import toolchain
from toolchain import BUILD, ENGINE, EM, HOST, WEB, run

ROOT = WEB.parent
DIST = WEB / "dist"
NATIVE = {
    "siltwake": ["main.c", "game.c", "art.c", "save.c"],
    "monster-garden": ["main.c", "game.c", "art.c"],
    "pocket-digger": ["main.c"],
    "boom-caves": ["main.cpp"],
}
LUA = {
    "bellforge": "actors combat conf game input main pixel rooms save scenery sound view",
    "duck-and-cover": "app art brain conf draw game icons ink input main menu save sound worlds",
    "crate-quay": "board conf game input main pixel rooms save view",
    "sprout-spout": "beds board conf friends game gardens hose input main menu pixel save scenery sound ui view",
    "sunken-summit": "app art conf draw hunter ink input main menu peak ruins save scenery sound",
    "tiny-dungeon": "actors art conf game ink main routes save sound view",
}


def native(game, files, out):
    cpp = game == "boom-caves"
    # SDL's software framebuffer calls Browser.createContext from inline JS.
    extra = ["-sDEFAULT_LIBRARY_FUNCS_TO_INCLUDE=$Browser"] if game == "pocket-digger" else []
    run("em++" if cpp else "emcc", "-std=gnu++17" if cpp else "-std=gnu11",
        "-O2", "-DNDEBUG", "-Ihost", "--use-port=sdl3", "-sSTACK_SIZE=2097152",
        *extra, *toolchain.LINK, *(f"../{game}/src/{file}" for file in files), "-o", out / f"{game}.js")


def package(game, names, out):
    with ZipFile(out / f"{game}.love", "w") as archive:
        for name in names.split():
            folder = ROOT / game / "game"
            if game == "tiny-dungeon" and name in ("conf", "main"):
                folder = ROOT / game / "packaging/love"
            script = (folder / f"{name}.lua").read_text()
            # Omit development notes from the public cartridges.
            script = "".join(line for line in script.splitlines(True) if not line.lstrip().startswith("--"))
            if name == "conf":
                script += """
local configure=love.conf
function love.conf(t)
    configure(t)
    t.modules.joystick=false
    t.window.resizable=false
end
"""
            if name == "main" and game == "tiny-dungeon":
                # The chest can open after an attack is buffered. Neither
                # that attack nor a held confirm should carry through a menu.
                script += """
local tick=game.tick
function game.tick(g,held,press)
    if g.pause or g.mode~='play' then
        g.buffer=0
        if held.a then input.button(g.swap==1 and 'b' or 'a',false) end
    end
    tick(g,held,press)
end
"""
            if name == "main":
                script += "\n" + (HOST / "love.lua").read_text()
            # ZipInfo gives every file a fixed timestamp and no local attributes.
            archive.writestr(ZipInfo(f"{name}.lua"), script, ZIP_DEFLATED)


def screenshot(game):
    png = (ROOT / game / "screenshots/gameplay.png").read_bytes()
    # Do not publish optional metadata, including EXIF.
    data = png[:8]
    offset = 8
    while offset < len(png):
        size, kind = struct.unpack_from(">I4s", png, offset)
        end = offset + size + 12
        if kind in (b"IHDR", b"PLTE", b"tRNS", b"IDAT", b"IEND"):
            data += png[offset:end]
        offset = end
    return data


def notices():
    parts = [(WEB / "credits.txt").read_text().strip(), (ROOT / "LICENSE").read_text().strip()]
    libs = ENGINE / "libs"
    bundled = ENGINE / "love/src/libraries"
    system = EM / "system/lib"
    sdl3 = EM / "cache/ports/sdl3/SDL-release-3.4.2"
    licenses = {
        "LÖVE and bundled libraries": ENGINE / "love/license.txt",
        "Lua 5.1.5": libs / "lua-5.1.5/COPYRIGHT",
        "FreeType 2.8.1": libs / "freetype-2.8.1/docs/FTL.TXT",
        "SDL 2.32.10": EM / "cache/ports/sdl2/SDL-release-2.32.10/LICENSE.txt",
        "SDL 3.4.2": sdl3 / "LICENSE.txt",
        "SDL YUV conversion": sdl3 / "src/video/yuv2rgb/LICENSE",
        "Emscripten 7.0.5": EM / "LICENSE",
        "musl": system / "libc/musl/COPYRIGHT",
        **godot.notices(),
        **{lib: system / lib / "LICENSE.TXT" for lib in ("compiler-rt", "libcxx", "libcxxabi", "llvm-libc", "libunwind")},
    }
    for name, file in licenses.items():
        parts.append(f"{name}\n\n{file.read_text().strip()}")
    # Several embedded libraries have more recent or additional terms than
    # the top-level notices. Take only the license blocks from the pinned files.
    def include(title, path, start="/*", end="*/"):
        text = path.read_text()
        begin = text.index(start)
        block = text[begin:text.index(end, begin) + len(end)]
        if "#include" in block or "#define" in block:
            raise ValueError(f"Unexpected source in {title} notice")
        parts.append(f"{title}\n\n{block.strip()}")

    include("zlib", libs / "zlib-1.2.12/zlib.h")
    include("SDL sorting", sdl3 / "src/stdlib/SDL_qsort.c", "/* Copyright (c) 1998")
    include("SDL rotation", sdl3 / "src/video/SDL_rotate.c", "Copyright (C) 2001")
    include("DDS parser", bundled / "ddsparse/ddsparse.cpp")
    include("LodePNG", bundled / "lodepng/lodepng.h")
    include("LZ4", bundled / "lz4/lz4.c")
    include("LZ4 optimal compression", bundled / "lz4/lz4opt.h")
    include("Lua string compatibility", bundled / "lua53/lstrlib.c", " * Copyright (C) 1994-2014")
    exr = bundled / "tinyexr/tinyexr.h"
    include("TinyEXR and OpenEXR", exr, "/*", "// End of OpenEXR license -------------------------------------------------")
    include("OpenEXR PIZ", exr, "// Copyright (c) 2004", "// (3 clause BSD license)")
    shader = bundled / "glslang/glslang/MachineIndependent"
    include("glslang types", shader / "gl_types.h")
    include("glslang preprocessor", shader / "preprocessor/Pp.cpp", "Copyright (c) 2002, NVIDIA",
            "NVIDIA HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.")
    include("glslang parser", shader / "glslang_tab.cpp", "/* A Bison parser", "version 2.2 of Bison.  */")
    # Most shader files share the 3Dlabs terms but name different contributors.
    holders = {line for path in shader.parent.rglob("*") if path.suffix in (".h", ".cpp")
               for line in path.read_text().splitlines()[:10] if line.startswith("// Copyright (")}
    parts.append("glslang contributors\n\n" + "\n".join(sorted(holders)))
    for source in ("propagateNoContraction.cpp", "attribute.cpp", "Versions.h"):
        include("glslang " + source.split(".")[0], shader / source, "// Copyright", "// POSSIBILITY OF SUCH DAMAGE.")
    return "\n\n----------------------------------------\n\n".join(parts) + "\n"


SITE = "index.html arcade.css arcade.js games.js runtime.js saves.js pad.js logo.svg star.svg stars.svg sky.svg _headers".split()
GAMES = [*NATIVE, *LUA, *godot.GAMES]
PUBLIC = {
    *SITE, "notices.txt", *godot.ASSETS, godot.WASM,
    *(game + ".png" for game in GAMES),
    *(game + ".love" for game in LUA),
    *(game + ext for game in [*NATIVE, "love"] for ext in (".js", ".wasm")),
}
# Emscripten's /home/web_user lives only in the virtual filesystem.
FORBIDDEN = (
    bytes(ROOT), b"/Users/", b"/home/runner/", b"/.t3/", b"/.git/",
    b"/Volumes/", b"/opt/homebrew/", b"/private/var/", b"sourceMappingURL=",
    b"BEGIN PRIVATE KEY", b"github_pat_", b"ghp_", b"CLOUDFLARE_", b"RG40XX", b"KNULLI",
)


def verify(directory):
    files = list(directory.iterdir())
    if {p.name for p in files} != PUBLIC:
        raise ValueError("Unexpected or missing arcade files")
    for path in files:
        if path.is_symlink() or not path.is_file() or not path.stat().st_size:
            raise ValueError(f"Expected a regular asset for {path.name}")
        if path.stat().st_size > 25 * 1024 * 1024:
            raise ValueError(f"Workers asset too large: {path.name}")
        data = path.read_bytes()
        if path.name == godot.WASM:
            godot.verify_engine(data)
        if path.suffix == ".love":
            with ZipFile(path) as archive:
                if archive.namelist() != [s + ".lua" for s in LUA[path.stem].split()]:
                    raise ValueError(f"Unexpected game contents in {path.name}")
                data += b"\n".join(archive.read(f) for f in archive.namelist())
        if path.suffix == ".png" and data != screenshot(path.stem):
            raise ValueError(f"Unexpected screenshot contents in {path.name}")
        if any(value in data for value in FORBIDDEN) or re.search(rb"\b[\da-fA-F]{32}\b", data):
            raise ValueError(f"Private or build metadata in {path.name}")
    print(f"Verified {len(PUBLIC)} static files including {len(LUA)} game archives", flush=True)


def build():
    toolchain.setup()
    love = toolchain.love()
    with TemporaryDirectory(dir=BUILD) as tmp:
        out = Path(tmp)
        for file in SITE:
            shutil.copyfile(WEB / "site" / file, out / file)
        for file in ("love.js", "love.wasm"):
            shutil.copyfile(love / file, out / file)
        for game, files in NATIVE.items():
            native(game, files, out)
        for game, names in LUA.items():
            package(game, names, out)
        godot.export(out)
        for game in GAMES:
            (out / f"{game}.png").write_bytes(screenshot(game))
        (out / "notices.txt").write_text(notices())
        verify(out)
        if DIST.exists():
            shutil.rmtree(DIST)
        out.rename(DIST)


class Preview(SimpleHTTPRequestHandler):
    def send_head(self):
        # Serve the same flat allowlist as Workers, never the source tree.
        name = urlsplit(self.path).path.removeprefix("/") or "index.html"
        if name not in PUBLIC or name == "_headers" or (DIST / name).is_symlink():
            self.send_error(404)
            return
        return super().send_head()

    def end_headers(self):
        for line in (DIST / "_headers").read_text().splitlines()[1:]:
            self.send_header(*line.strip().split(": ", 1))
        super().end_headers()

    def log_message(self, *args):
        pass


def test(server, browsers):
    run("npm", "ci", "--ignore-scripts", "--no-audit", "--no-fund")
    run("node", "node_modules/playwright/cli.js", "install", "--only-shell", *browsers)
    run("python3", "-m", "unittest", "discover", "-s", "tests")
    Thread(target=server.serve_forever, daemon=True).start()
    run("node", "tests/play.mjs", f"http://127.0.0.1:{server.server_port}/", *browsers)
    verify(DIST)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("command", choices=["build", "preview", "test"])
    parser.add_argument("--port", type=int, default=8432)
    parser.add_argument("--browser", choices=["chromium", "firefox", "webkit"], action="append")
    args = parser.parse_args()
    build()
    if args.command == "build":
        return
    port = args.port if args.command == "preview" else 0
    with ThreadingHTTPServer(("127.0.0.1", port), partial(Preview, directory=DIST)) as server:
        if args.command == "test":
            test(server, args.browser or ["chromium", "firefox", "webkit"])
        else:
            print(f"Dungeon Arcade at http://127.0.0.1:{server.server_port}/", flush=True)
            server.serve_forever()


if __name__ == "__main__":
    main()
