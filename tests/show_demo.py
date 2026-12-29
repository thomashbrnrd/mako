"""Plays the demo disc (tests/demo_disc.py) in its window, photographs the screen, and checks each of its squares.

python3 tests/show_demo.py EXECUTABLE DIRECTORY [OPTION ...]   needs Pillow; writes DIRECTORY/screen.png
"""

import io
import os
import shutil
import subprocess
import sys
import time
from pathlib import Path

from demo_disc import SQUARES, WRONG
from PIL import Image, ImageCms, ImageGrab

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


def photograph(game, folder):
    if sys.platform != "darwin":
        return ImageGrab.grab().convert("RGB")
    # Only the window, even behind others, and without the colours of this screen.
    file = folder / "screen.png"
    tool = Path(__file__).parents[1] / "tools/capture_window.sh"
    subprocess.run([tool, file, str(game.pid)], check=False, capture_output=True)
    if not file.exists():
        return Image.new("RGB", (1, 1))
    picture = Image.open(file)
    screen = ImageCms.ImageCmsProfile(io.BytesIO(picture.info["icc_profile"]))
    return ImageCms.profileToProfile(
        picture.convert("RGB"), screen, ImageCms.createProfile("sRGB")
    )


def main():
    executable, folder = sys.argv[1], Path(sys.argv[2])
    (folder / "screen.png").unlink(missing_ok=True)
    command = [executable, folder / "demo.dol", "--disc", folder / "demo.iso"]
    command += ["--render", "--mute", "--memcard", folder / "card.raw"]
    command += ["--window", "640x480"]  # whole on the small screen of GitHub's Windows
    # At a scale that is not whole, edges may land on the centers of pixels.
    command += ["--scale", "1.5", "--widescreen", *sys.argv[3:]]
    env = os.environ | {"PPC_ALLOW_CPU_ADAPTER": "1"}  # GitHub has no graphics card
    home = folder.resolve() / "home"  # nothing of an earlier run or of the user
    shutil.rmtree(home, ignore_errors=True)
    home.mkdir()
    env |= dict.fromkeys(["HOME", "APPDATA", "XDG_DATA_HOME"], str(home))
    with open(folder / "log.txt", "w") as log:
        game = subprocess.Popen(command, stdout=log, stderr=log, env=env)
    try:
        for _ in range(20):  # software rendering starts slowly
            time.sleep(2)
            picture = photograph(game, folder)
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
    if list(home.rglob("DEME01/code/*")):
        sys.exit("the module's translation was not used")
    print("every square is right")


if __name__ == "__main__":
    main()
