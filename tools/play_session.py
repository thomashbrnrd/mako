#!/usr/bin/env python3
"""Records a play session, to replay it exactly without the player: to debug, to measure.

Usage: tools/play_session.py RMCP01 [--from SAVE] [options for the engine, such as --widescreen]

Opens the game at normal speed, with sound; close the window to stop. A session goes on from the save the last one
left; the first starts from SAVE, a copy of the player's own save, or nothing. Each has its folder in
~/Library/Application Support/ppcrecomp/<ID>/sessions/ (never in the repository):
  tape.txt    the controllers, field by field; everything else is computed again on replay (runtime/tape.hpp)
  start*      the save it started from; "end*" the one it left
  log.txt     messages
  frame-times.txt, frame-times.txt.shown    milliseconds between the game's frames, and between pictures on the screen
  route.txt   replays it 4 times faster with tools/drive.py; copy it to add waits and captures
A change to the emulated clock (runtime/hw.cpp) or to a game's timing makes a recording drift: note the commit.
"""

import argparse
import shutil
import subprocess
import sys
import time
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from games import CARDS, ROOT, is_wii, player


def main():
    parser = argparse.ArgumentParser(
        description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter
    )
    parser.add_argument("game")
    parser.add_argument(
        "--from", dest="save", type=Path, help="memory card, or folder of Wii storage"
    )
    args, options = parser.parse_known_args()
    command = player(args.game)
    wii = is_wii(args.game)
    suffix = "" if wii else ".raw"
    sessions = CARDS / args.game / "sessions"
    own = CARDS / "nand" if wii else CARDS / args.game / "MemoryCardA.raw"
    save = args.save or max(
        sessions.glob(f"*/end{suffix}"), default=own
    )  # folders are named by date
    folder = sessions / time.strftime("%Y-%m-%d-%H%M%S")
    folder.mkdir(parents=True)
    start, end = folder / f"start{suffix}", folder / f"end{suffix}"
    if save.exists():
        for target in (start, end):
            shutil.copytree(save, target) if wii else shutil.copy(save, target)
    commit = subprocess.run(
        ["git", "describe", "--always", "--dirty"],
        cwd=ROOT,
        capture_output=True,
        text=True,
        check=False,
    ).stdout.strip()
    (folder / "route.txt").write_text(
        f"# Played on {folder.name}, commit {commit}.\ngame {args.game}\n"
        + (f"card {start}\n" if save.exists() else "")
        + (f"options {' '.join(options)}\n" if options else "")
        + "replay tape.txt\nreplay-end\ncapture end\n"
    )
    print(folder, flush=True)
    with open(folder / "log.txt", "w") as log:
        code = subprocess.run(
            [
                *command,
                "--render",
                "--record",
                folder / "tape.txt",
                "--frame-times",
                folder / "frame-times.txt",
                "--nand" if wii else "--memcard",
                end,
                *options,
            ],
            stdout=subprocess.DEVNULL,
            stderr=log,
            check=False,
        ).returncode
    times = sorted(
        float(t) for t in (folder / "frame-times.txt.shown").read_text().split()
    )
    print(
        f"exit code {code}; {sum(times) / 60000:.1f} minutes, on the screen: median {times[len(times) // 2]:.1f} ms, "
        f"95th percentile {times[len(times) * 95 // 100]:.1f} ms, "
        f"99th {times[len(times) * 99 // 100]:.1f} ms, longest {times[-1]:.0f} ms"
    )


if __name__ == "__main__":
    main()
