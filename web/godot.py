"""Export separate packs with one single-threaded Godot runtime."""
import gzip
from hashlib import sha256
import os
from pathlib import Path
import platform
import shutil
from subprocess import check_output
from tempfile import TemporaryDirectory
from zipfile import ZipFile

from toolchain import BUILD, WEB, download, replace, run

GAMES = ("quiver-deep", "cairn-key")
RUNTIME = ["godot.js", "godot.audio.worklet.js", "godot.audio.position.worklet.js"]
ASSETS = [*RUNTIME, *(game + ".pck" for game in GAMES)]
WASM = "godot.wasm.gz"
VERSION = "4.7.2-stable"
EDITORS = {
    "Darwin": ("macos.universal", "Godot.app/Contents/MacOS/Godot",
               "c58a24e31d720be9d62f60cb5627c4e695fb72f21b0cfe1bc9ccaa9a3b3ba63e"),
    "Linux": ("linux.x86_64", f"Godot_v{VERSION}_linux.x86_64",
              "cadd3204e728a35d3f13adb7fd0d7902636b79f6b95c40c265eb73b6c35329e4"),
}


def release(suffix, digest):
    name = f"Godot_v{VERSION}_{suffix}"
    return download(name, f"https://github.com/godotengine/godot-builds/releases/download/{VERSION}/{name}", digest)


def notices():
    url = f"https://raw.githubusercontent.com/godotengine/godot/{VERSION}/"
    return {
        "Godot Engine " + VERSION: download("LICENSE.txt", url + "LICENSE.txt",
            "b0435e3b3e4e55238f05f4b306f30524a1b2e20147810d436eaa554fa6855c80"),
        "Godot third-party notices": download("COPYRIGHT.txt", url + "COPYRIGHT.txt",
            "cb1980c88089573bcacd7221d777c689bb8bbd778799f24c27fca0fe5f774d6d"),
    }


def export(out):
    target, executable, digest = EDITORS[platform.system()]
    editor = release(target + ".zip", digest)
    templates = release("export_templates.tpz", "f298490b8d44d934be425a5a65a51bf15f422428b229a06a6e11d9ffea248011")
    with TemporaryDirectory(dir=BUILD) as tmp:
        work = Path(tmp)
        run("unzip", "-q", editor, "-d", work)
        with ZipFile(templates) as archive:
            template = "web_nothreads_release.zip"
            (work / template).write_bytes(archive.read("templates/" + template))
        packer = WEB.parent / "handheld/godot/pack.pl"
        if packer.is_symlink() or not packer.is_file():
            raise ValueError("Missing or unsafe Godot packer")
        for index, game in enumerate(GAMES):
            project = work / game
            project.mkdir()
            sources = check_output(["perl", packer, game, "--list"], text=True)
            for name in sources.splitlines():
                shutil.copyfile(WEB.parent / game / "game" / name, project / name)
            for name in ("export_presets.cfg", "arcade.gd"):
                shutil.copyfile(WEB / "host" / name, project / name)
            # Keep scenes as inspectable text without hashed editor cache paths.
            with (project / "project.godot").open("a") as config:
                config.write("\n[editor]\nexport/convert_text_resources_to_binary=false\n")
                config.write('\n[autoload]\nArcade="*res://arcade.gd"\n')
            # Only the first project needs to export the shared engine.
            full = index == 0
            mode = "--export-release" if full else "--export-pack"
            target = work / "godot.html" if full else out / (game + ".pck")
            run(work / executable, "--headless", "--audio-driver", "Dummy", "--path", project,
                mode, "Web", target,
                env=dict(os.environ, HOME=tmp, XDG_CONFIG_HOME=tmp, XDG_DATA_HOME=tmp, XDG_CACHE_HOME=tmp))
            if full:
                shutil.copyfile(work / "godot.pck", out / (game + ".pck"))
        for name in RUNTIME:
            shutil.copyfile(work / name, out / name)
        # Keep the arcade favicon. Godot's default blob icon violates our CSP.
        loader = out / "godot.js"
        replace(loader, "link.href=GodotDisplay.window_icon", 'link.href="star.svg"')
        # Workers caps assets at 25 MiB and applies its own HTTP compression.
        # Stream the smaller file through the browser's built-in gzip decoder.
        replace(loader, 'preloader.loadPromise(`${loadPath}.wasm`', 'preloader.loadPromise(`${loadPath}.wasm.gz`')
        replace(loader, "response.clone().body", 'response.body.pipeThrough(new DecompressionStream("gzip"))')
        data = (work / "godot.wasm").read_bytes()
        (out / WASM).write_bytes(gzip.compress(data, compresslevel=6, mtime=0))


def verify_engine(data):
    # The stock binary contains PEM parser labels. Require an exact match
    # instead of exempting those strings from the general metadata check.
    if sha256(gzip.decompress(data)).hexdigest() != "fc74679e3b97f76878947fcd4fbe1268cbfa6188182a2e33bbc3f5dc9bfa57d0":
        raise ValueError("Unexpected Godot engine")
