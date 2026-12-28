#!/usr/bin/env python3
"""Walks (or rides) the player's character to points of the map, in a game started with --control PIPE.

Usage: tools/walk.py GZ2P01 PIPE LOG [--radius N] [--fields N] X,Z [X,Z ...]   without a point: prints where it stands

LOG is the file that receives the game's messages. Each step reads the position and the camera (`peek`,
runtime/control.hpp) and pushes the stick toward the point; it goes around nothing: give points along the path.
On horseback, longer steps: --radius 250 --fields 16.
"""

import argparse
import math
import struct
import sys
import time

# Per game: pointers to the character's position, to the camera's, and to the point the camera looks at (x, y, z).
GAMES = {
    "GZ2P01": ("8040DF0C 4D0", "8040DED4 D8", "8040DED4 E4"),
    "GZLP01": ("803D21F4 1F8", "803D2040 D8", "803D2040 E4"),
}


def main():
    parser = argparse.ArgumentParser(
        description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter
    )
    parser.add_argument("game", choices=GAMES)
    parser.add_argument("pipe")
    parser.add_argument("log")
    parser.add_argument("--radius", type=float, default=120)
    parser.add_argument("--fields", type=int, default=8)
    parser.add_argument("points", nargs="*")
    args = parser.parse_args()

    with open(args.pipe, "w") as pipe, open(args.log, errors="replace") as log:
        log.seek(0, 2)

        def step(command=""):
            """Plays the command; returns the position (x, z) and the direction of the camera."""
            pipe.write(
                command + "\n" + "".join(f"peek {p}\n" for p in GAMES[args.game])
            )
            pipe.flush()
            values, line, since = [], "", time.monotonic()
            while len(values) < 3:
                if time.monotonic() - since > 20:
                    sys.exit("the game does not answer")
                line += log.readline()
                if not line.endswith("\n"):
                    time.sleep(0.003)
                    continue
                if line.startswith("control: peek"):
                    words = [int(w, 16) for w in line.split()[3:6]]
                    values.append(struct.unpack(">3f", struct.pack(">3I", *words)))
                line = ""
            (x, _, z), eye, aim = values
            return (x, z), math.atan2(aim[0] - eye[0], eye[2] - aim[2])

        at, camera = step()
        for point in args.points:
            goal = tuple(map(float, point.split(",")))
            nearest, lost = math.inf, 0
            while (left := math.dist(at, goal)) > args.radius and lost < 45:
                nearest, lost = (
                    (left, 0) if left < nearest - 15 else (nearest, lost + 1)
                )
                turn = math.atan2(goal[0] - at[0], at[1] - goal[1]) - camera
                if lost > 20:  # against something: try each side
                    turn += 1.1 if lost // 12 % 2 else -1.1
                before = at
                at, camera = step(
                    f"stick {round(110 * math.sin(turn))} {round(110 * math.cos(turn))} {args.fields}"
                )
                if math.dist(before, at) > 600:
                    print("another place")
                    return
            print(
                f"{point}: at {at[0]:.0f},{at[1]:.0f}"
                + (" STUCK" if lost >= 45 else "")
            )
            if lost >= 45:
                sys.exit(1)
        if not args.points:
            print(f"{at[0]:.0f},{at[1]:.0f}")


if __name__ == "__main__":
    main()
