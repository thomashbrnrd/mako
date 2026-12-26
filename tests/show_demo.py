"""Plays the demo disc (tests/demo_disc.py) in its window, photographs the screen, and checks the triangle is there.

python3 tests/show_demo.py EXECUTABLE DIRECTORY   needs Pillow; writes DIRECTORY/screen.png
"""

import os
import subprocess
import sys
import time
from pathlib import Path

from PIL import ImageGrab

# The background, then the triangle's corners a little inside.
COLOURS = [(32, 64, 128), (230, 13, 13), (13, 230, 13), (13, 13, 230)]


def seen(picture, colour):
    return any(
        all(abs(a - b) < 24 for a, b in zip(pixel, colour))
        for _, pixel in picture.getcolors(picture.width * picture.height)
    )


def main():
    executable, folder = sys.argv[1], Path(sys.argv[2])
    command = [executable, folder / "demo.dol", "--disc", folder / "demo.iso"]
    command += ["--render", "--mute", "--memcard", folder / "card.raw"]
    env = os.environ | {"PPC_ALLOW_CPU_ADAPTER": "1"}  # GitHub has no graphics card
    with open(folder / "log.txt", "w") as log:
        game = subprocess.Popen(command, stdout=log, stderr=log, env=env)
    try:
        for _ in range(20):  # software rendering starts slowly
            time.sleep(2)
            picture = ImageGrab.grab().convert("RGB")
            missing = [c for c in COLOURS if not seen(picture, c)]
            if not missing or game.poll() is not None:
                break
    finally:
        ended = game.poll()
        game.kill()
    picture.save(folder / "screen.png")
    print((folder / "log.txt").read_text()[-4000:])
    if ended is not None:
        sys.exit(f"the game stopped by itself: {ended}")
    if missing:
        sys.exit(f"colours not on the screen: {missing}")
    print("the triangle is on the screen")


if __name__ == "__main__":
    main()
