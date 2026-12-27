#!/usr/bin/env python3
"""How far does a game go? Translates it, builds it, plays it blindly and shows what was on screen.

Usage: tools/try_game.py GALP01 [GP6P01 ...] [--shots 24] [--play]
       tools/try_game.py --list

Discs are found in ~/roms/gamecube by their ID (tools/games.py). Everything goes to build/games/<ID>: the generated C
with the game's library, screenshots/ and sheet.png (all screenshots in order, one every 5 s of game time). The player presses Start,
then A, over and over: enough to leave titles and menus. The verdict is for a human (or an agent) looking at the sheet;
write it in docs/compatibilite.md.
"""

import argparse
import re
import subprocess
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from games import GAMES, ROOT, discs
from rebuild import build_engine, rebuild

PRESSES = ["press start 6", "wait 144", "press a 6", "wait 144"]  # 300 frames, 5 s


def play(game, home, shots):
    screenshots = home / "screenshots"
    screenshots.mkdir(exist_ok=True)
    for old in screenshots.glob("*.png"):
        old.unlink()
    route = [f"game {game}", "speed 4"]
    for i in range(shots):
        route += PRESSES + [f"capture {i:02}"]
    (home / "route.txt").write_text("\n".join(route) + "\n")
    played = subprocess.run(
        [
            sys.executable,
            ROOT / "tools" / "drive.py",
            home / "route.txt",
            "--out",
            screenshots,
        ],
        capture_output=True,
        text=True,
        check=False,
    )
    images = sorted(screenshots.glob("*.png"))
    if images:
        sheet(images, home / "sheet.png")
    log = (screenshots / "log.txt").read_text(errors="replace")
    frames = re.findall(r"^frame (\d+)", log, re.MULTILINE)
    print(
        f"{game}: {len(images)}/{shots} screenshots, {frames[-1] if frames else 0} frames drawn, {home / 'sheet.png'}"
    )
    if played.returncode:
        print("  " + "\n  ".join(played.stderr.strip().splitlines()[-12:]))


def sheet(images, out, columns=6, width=320, height=215):
    inputs = [a for i in images for a in ("-i", str(i))]
    scale = "".join(f"[{i}]scale={width}:{height}[s{i}];" for i in range(len(images)))
    layout = "|".join(
        f"{i % columns * width}_{i // columns * height}" for i in range(len(images))
    )
    stack = (
        "".join(f"[s{i}]" for i in range(len(images)))
        + f"xstack=inputs={len(images)}:fill=black:layout={layout}"
    )
    graph = scale + stack if len(images) > 1 else f"[0]scale={width}:{height}"
    subprocess.run(
        ["ffmpeg", "-loglevel", "error", "-y", *inputs, "-filter_complex", graph, out],
        check=True,
    )


def main():
    parser = argparse.ArgumentParser(
        description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter
    )
    parser.add_argument("games", nargs="*")
    parser.add_argument("--shots", type=int, default=24)
    parser.add_argument("--play", action="store_true", help="play the existing build")
    parser.add_argument("--list", action="store_true", help="the discs found")
    args = parser.parse_args()
    if args.list:
        for game, disc in discs().items():
            print(game, disc.name)
    for game in args.games:
        home = ROOT / "build" / "games" / game
        home.mkdir(parents=True, exist_ok=True)
        if game not in GAMES and not args.play:
            build_engine()
            rebuild(game)
        play(game, home, args.shots)


if __name__ == "__main__":
    main()
