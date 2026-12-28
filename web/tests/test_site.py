"""Regression checks for the exact publication boundary."""
import gzip
import hashlib
import json
from pathlib import Path
import shutil
import subprocess
from tempfile import TemporaryDirectory
from textwrap import dedent
import unittest
from unittest.mock import patch
from zipfile import ZipFile

import arcade
import godot
import toolchain


class Publication(unittest.TestCase):
    def copy_site(self):
        temp = TemporaryDirectory(dir=arcade.BUILD)
        self.addCleanup(temp.cleanup)
        return shutil.copytree(arcade.DIST, Path(temp.name) / "site")

    @unittest.skipUnless(shutil.which("luajit"), "Tiny Dungeon input replay requires LuaJIT")
    def test_tiny_weapon_input(self):
        with TemporaryDirectory() as tmp:
            with ZipFile(arcade.DIST / "tiny-dungeon.love") as archive:
                archive.extractall(tmp)
            subprocess.run(["luajit", arcade.WEB / "tests/tiny-input.lua"], cwd=tmp, check=True)

    def test_only_public_files(self):
        out = self.copy_site()
        arcade.verify(out)
        for extra in (".git", "proof.html", ".env", "map.js.map"):
            path = out / extra
            path.touch()
            with self.assertRaises(ValueError):
                arcade.verify(out)
            path.unlink()

    def test_archives_and_metadata(self):
        out = self.copy_site()
        with ZipFile(out / "duck-and-cover.love", "a") as archive:
            archive.writestr("../test.lua", "return 1")
        with self.assertRaisesRegex(ValueError, "game contents"):
            arcade.verify(out)

    def test_leaked_path(self):
        out = self.copy_site()
        with (out / "love.wasm").open("ab") as wasm:
            wasm.write(bytes(arcade.ROOT))
        with self.assertRaisesRegex(ValueError, "metadata"):
            arcade.verify(out)

    def test_godot_assets(self):
        out = self.copy_site()
        with (out / godot.WASM).open("wb") as file:
            file.truncate(25 * 1024 * 1024 + 1)
        with self.assertRaisesRegex(ValueError, "too large"):
            arcade.verify(out)
        (out / godot.WASM).write_bytes(gzip.compress(b"another engine"))
        with self.assertRaisesRegex(ValueError, "Unexpected Godot"):
            arcade.verify(out)

    def test_config(self):
        publish = arcade.WEB / "publish"
        config = json.loads((publish / "wrangler.json").read_text())
        self.assertEqual(config["routes"], [{"pattern": "games.klacan.sk", "custom_domain": True}])
        self.assertFalse(config["workers_dev"])
        self.assertFalse(config["preview_urls"])
        self.assertEqual(set(config), {"name", "compatibility_date", "workers_dev", "preview_urls", "routes", "assets"})
        self.assertEqual(set(config["assets"]), {"directory"})
        self.assertEqual(config["name"], "pixel-arcade")
        self.assertEqual((publish / config["assets"]["directory"]).resolve(), arcade.DIST)

    def test_standalone_licenses(self):
        notice = (arcade.ROOT / "LICENSE").read_bytes()
        for game in ("monster-garden", "tiny-dungeon", "boom-caves", "pocket-digger"):
            with self.subTest(game=game):
                self.assertEqual((arcade.ROOT / game / "LICENSE").read_bytes(), notice)

    def test_notices(self):
        text = (arcade.DIST / "notices.txt").read_text()
        self.assertTrue(text.startswith("Dungeon Arcade · Credits and licenses\n"))
        self.assertIn((arcade.ROOT / "LICENSE").read_text(), text)
        for credit in ("Godot Engine contributors", "Godot third-party notices", "Juan Linietsky, Ariel Manzur",
                       "Bitstream Vera", "PhysicsFS", "Lua 5.1.5", "SDL 2.", "SDL 3.", "Emscripten", "FreeType",
                       "Adrien Descamps", "NVIDIA Corporation", "ARM Limited", "The ANGLE Project Authors",
                       "Przemyslaw Skibinski", "The Khronos Group Inc.", "2016 Google, Inc."):
            self.assertTrue(credit in text, f"Missing credit: {credit}")
        linked = (arcade.BUILD / "love-build/love/love.map").read_text().lower()
        for library in ("liblua51.a", "libz.a("):
            self.assertTrue(library in linked, f"Missing library: {library}")
        options = arcade.BUILD / "love-build/freetype/include/freetype/config/ftoption.h"
        self.assertTrue("#define FT_CONFIG_OPTION_SYSTEM_ZLIB" in options.read_text().splitlines(),
                        "FreeType must use the pinned zlib")
        for unused in ("mpg123", "modplug", "libogg", "libvorbis", "libtheora", "openal-soft", "liblove_3p_wuff"):
            self.assertFalse(unused in linked, unused)

    def test_embedded_notices(self):
        text = (arcade.DIST / "notices.txt").read_text()
        libs = arcade.ENGINE / "love/src/libraries"
        google = (libs / "glslang/glslang/MachineIndependent/propagateNoContraction.cpp").read_text()
        exr = (libs / "tinyexr/tinyexr.h").read_text()
        # Compare whole license blocks, including the contributor and ILM terms.
        for block in (google.split("\n\n")[0].removeprefix("//\n"), exr.split("#ifndef")[0].strip(),
                      exr[exr.index("// Copyright (c) 2004"):exr.index("//\n\nstruct PIZChannelData")].strip()):
            self.assertTrue(block in text, block.splitlines()[0])
        for directive in ("#include", "#define"):
            self.assertFalse(directive in text, f"Unexpected source directive: {directive}")

    def test_only_verified_downloads_are_cached(self):
        digest = hashlib.sha256(b"release").hexdigest()
        with TemporaryDirectory(dir=arcade.BUILD) as tmp, patch.object(toolchain, "BUILD", Path(tmp)):
            with patch.object(toolchain, "run") as curl:
                def download(*args):
                    Path(args[args.index("--output") + 1]).write_bytes(content)

                curl.side_effect = download
                content = b"partial"
                with self.assertRaisesRegex(ValueError, "SHA-256"):
                    toolchain.download("sdk", "https://example.invalid", digest)
                self.assertFalse((Path(tmp) / "downloads/sdk").exists())
                content = b"release"
                cached = toolchain.download("sdk", "https://example.invalid", digest)
                cached.write_bytes(b"damaged")
                toolchain.download("sdk", "https://example.invalid", digest)
                self.assertEqual(cached.read_bytes(), content)

    def test_publish_guard(self):
        workflows = arcade.ROOT / ".github/workflows"
        build, caller = (workflows / "arcade.yml").read_text().split("\n  publish:\n")
        publish = (workflows / "publish-arcade.yml").read_text()
        self.assertNotIn("CLOUDFLARE_", build)
        self.assertIn("github.run_attempt", build)
        self.assertIn("needs.build.outputs.artifact-id", caller)
        release = ("github.event_name == 'push' && github.repository == 'dungeon-foundry/games' && "
                   "github.ref == 'refs/heads/main' && github.event.deleted == false && "
                   "github.actor == 'reneklacan' && github.triggering_actor == github.actor")
        self.assertIn(f"if: &release >- {release} id: bundle", " ".join(build.split()))
        self.assertIn("if: *release\n", caller)
        self.assertIn(f"if: >- {release} && github.workflow_ref == "
                      "'dungeon-foundry/games/.github/workflows/arcade.yml@refs/heads/main' && "
                      "inputs.artifact-id != '' permissions:", " ".join(publish.split()))
        self.assertIn("artifact-ids: ${{ inputs.artifact-id }}", publish)
        self.assertIn("queue: max", publish)
        self.assertNotIn("cancel-in-progress: true", publish)
        self.assertNotIn("actions/checkout", publish)

        # Run the actual shell guard in isolation, with no executable search
        # path, checkout, network lookup, credentials or Wrangler command.
        commands = dedent(publish.split("run: |\n")[1])
        guard, deploy = commands.rstrip().rsplit("\n", 1)
        self.assertEqual(deploy, "./node_modules/.bin/wrangler deploy")
        stub = 'gh() { printf "%s" "$MAIN"; return "$STATUS"; }\n'
        for head, status, expected in (("current", 0, True), ("older", 0, False),
                                        ("", 0, False), ("current", 1, False)):
            result = subprocess.run(["/bin/bash", "-e", "-c", stub + guard + "\necho ready"],
                                    env={"PATH": "", "GITHUB_SHA": "current", "MAIN": head, "STATUS": str(status),
                                         "CLOUDFLARE_ACCOUNT_ID": "test", "CLOUDFLARE_API_TOKEN": "test"},
                                    cwd=arcade.BUILD, text=True, capture_output=True)
            self.assertEqual("ready" in result.stdout, expected, (head, status))
