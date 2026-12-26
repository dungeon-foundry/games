"""Exercise the actual extracted executable with a disposable, blocked profile."""
from pathlib import Path
import subprocess
import sys

root = Path(sys.argv[1])
app = root / "Pocket Digger 1.1.2.app"
binary = Path("Contents/MacOS/Pocket Digger")
block = root / "blocked"
block.touch()
profile = block / "save"
env = dict(PATH="/usr/bin:/bin", HOME=str(root / "Local Profile"), TMPDIR=str(root),
           SDL_VIDEO_DRIVER="dummy", SDL_AUDIO_DRIVER="dummy",
           POCKET_OFFSCREEN="replay", POCKET_SAVE_DIR=str(profile))


def tap(frame, scan, pad=0):
    return f"{frame} {pad} {scan} 1\n{frame+4} {pad} {scan} 0\n"


# Space, pause, unpause, pause, up to Save and Exit, confirm.
with subprocess.Popen([app / binary], env=env, stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                      text=True, cwd=root) as game:
    game.stdin.write(tap(1, 44) + tap(16, 41) + tap(26, 41) + tap(36, 41) +
                     tap(46, 82) + tap(56, 44))
    game.stdin.flush()
    modes = []
    for line in game.stdout:
        print(line, end="")
        modes.append(int(line.split()[1].split("=")[1]))
        if modes[-1] == 10:
            assert "finds=1" in line and "error=1" in line
            break
    assert modes == [0, 5, 0, 5, 10], modes
    block.unlink()
    out, _ = game.communicate(tap(66, 44), timeout=10)
    print(out, end="")
    assert game.returncode == 0 and "serial=1 error=0" in out

# Relocate the app while leaving the profile in place. Resume and save another step.
moved = root / "Different Working Directory" / app.name
app.rename(moved)
result = subprocess.run([moved / binary], input=tap(1, 79) + tap(16, 41) + tap(26, 82) + tap(36, 44),
                        env=env, text=True, cwd=root, capture_output=True, timeout=10, check=True)
print(result.stdout, end="")
assert "xy=19,3 finds=1" in result.stdout.splitlines()[0]
assert "xy=20,3 finds=1" in result.stdout and "serial=2 error=0" in result.stdout
print("PASS extracted pause/resume, blocked save, retry, relocation and saved exit")

# SDL pad left, Start, up twice, swap with South, immediately confirm with
# East to swap back, then down and South to save and exit.
buttons = [13, 6, 11, 11, 0, 1, 12, 0]
events = "".join(tap(1+i*12, button, 1) for i, button in enumerate(buttons))
result = subprocess.run([moved / binary], input=events, env=env, text=True, cwd=root,
                        capture_output=True, timeout=10, check=True)
assert "xy=20,3 finds=1" in result.stdout.splitlines()[0]
assert "mode=5 site=0 xy=19,3" in result.stdout and "serial=4 error=0" in result.stdout
print("PASS extracted pad movement, both swaps, immediate confirmation and exit")
