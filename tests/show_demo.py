"""Plays the demo disc (tests/demo_disc.py) in its window, photographs the screen, and checks each of its squares.

python3 tests/show_demo.py EXECUTABLE DIRECTORY   needs Pillow; writes DIRECTORY/screen.png
"""

import os
import subprocess
import sys
import time
from pathlib import Path

from demo_disc import SQUARES, WRONG
from PIL import ImageGrab

COLOURS = {
    "the background": (32, 64, 128),
    "the triangle's red": (230, 13, 13),  # a little inside its corners
    "its green": (13, 230, 13),
    "its blue": (13, 13, 230),
    **SQUARES,
}


def seen(picture, colour):
    return any(
        all(abs(a - b) < 24 for a, b in zip(pixel, colour))
        for _, pixel in picture.getcolors(picture.width * picture.height)
    )


def main():
    executable, folder = sys.argv[1], Path(sys.argv[2])
    command = [executable, folder / "demo.dol", "--disc", folder / "demo.iso"]
    command += ["--render", "--mute", "--memcard", folder / "card.raw"]
    command += ["--window", "640x480"]  # whole on the small screen of GitHub's Windows
    env = os.environ | {"PPC_ALLOW_CPU_ADAPTER": "1"}  # GitHub has no graphics card
    with open(folder / "log.txt", "w") as log:
        game = subprocess.Popen(command, stdout=log, stderr=log, env=env)
    try:
        for _ in range(20):  # software rendering starts slowly
            time.sleep(2)
            picture = ImageGrab.grab().convert("RGB")
            missing = [what for what, c in COLOURS.items() if not seen(picture, c)]
            wrong = seen(picture, WRONG)
            if not (missing or wrong) or game.poll() is not None:
                break
    finally:
        ended = game.poll()
        game.kill()
    picture.save(folder / "screen.png")
    print((folder / "log.txt").read_text()[-4000:])
    if ended is not None:
        sys.exit(f"the game stopped by itself: {ended}")
    if missing or wrong:
        sys.exit(f"not right on the screen: {missing or 'a part of a square'}")
    print("every square is right")


if __name__ == "__main__":
    main()
