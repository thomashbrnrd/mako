#!/usr/bin/env python3
"""How much a game sounds like the original: plays a route in our port and in Dolphin, both recorded, and compares loudness.

Usage: tools/compare_sound.py GZLP01 [--scenario FILE] [--card FILE] [--out DIR] [--hle]

Dolphin runs the game's own sound program (LLE), so it plays what the console does; --hle takes its rewritten one, for
the games the other leaves silent (Super Mario Sunshine). Prints, every 30 s, our level over Dolphin's: 1 = the same,
for the centre (left + right), the sides (left - right) and four bands of the centre. The two games drift by a few
seconds: a lone figure means little, the same one all along is a defect. The recordings stay in DIR.
"""

import argparse
import shutil
import subprocess
import sys
import tempfile
import wave
from itertools import pairwise
from pathlib import Path

import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parent))
import compare_images
from games import ROOT, keep_display_on

BANDS = [60, 250, 1000, 4000, 12000]  # Hz
WINDOW = 20  # seconds


def recording(out, hle):
    """subprocess.Popen, with the options that make either side record its sound."""

    class Recorded(subprocess.Popen):
        def __init__(self, command, *args, **kwargs):
            command = [str(c) for c in command]
            self.user = None
            if command[0].endswith("MacOS/Dolphin"):
                self.user = Path(command[command.index("-u") + 1])
                for option in (
                    "DSP.DumpAudio=True",
                    "DSP.DumpAudioSilent=True",
                    f"Core.DSPHLE={hle}",
                ):
                    command += ["-C", f"Dolphin.{option}"]
            elif "--render" in command:
                command += ["--wav", str(out / "ours.wav")]
            super().__init__(command, *args, **kwargs)

        def wait(self, *args, **kwargs):
            code = super().wait(*args, **kwargs)
            if self.user:
                for dump in (self.user / "Dump" / "Audio").glob("*dspdump.wav"):
                    shutil.copy(dump, out / "dolphin.wav")
            return code

    return Recorded


def load(path):
    with wave.open(str(path)) as f:
        frames = np.frombuffer(f.readframes(f.getnframes()), "<i2")
        return frames.reshape(-1, 2).astype(float), f.getframerate()


def levels(sound, rate):
    centre, sides = sound.mean(1), (sound[:, 0] - sound[:, 1]) / 2
    spectrum = np.abs(np.fft.rfft(centre)) ** 2
    edges = [int(hz * len(centre) / rate) for hz in BANDS]
    bands = [np.sqrt(2 * spectrum[a:b].sum()) / len(centre) for a, b in pairwise(edges)]
    return np.array([np.sqrt((x**2).mean()) for x in (centre, sides)] + bands)


def main():
    parser = argparse.ArgumentParser(
        description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter
    )
    parser.add_argument("game")
    parser.add_argument("--scenario", type=Path)
    parser.add_argument("--card", type=Path)
    parser.add_argument("--out", type=Path)
    parser.add_argument("--hle", action="store_true")
    args = parser.parse_args()
    args.scenario = args.scenario or ROOT / "tests" / "routes" / args.game / "bench.txt"
    out = args.out or ROOT / "build" / "compare" / args.game / "sound"
    shutil.rmtree(out, ignore_errors=True)
    out.mkdir(parents=True)
    keep_display_on()
    subprocess.Popen = recording(out, args.hle)
    with tempfile.TemporaryDirectory() as shots:
        compare_images.record(args, Path(shots) / "shots")
    ours, rate = load(out / "ours.wav")
    theirs, their_rate = load(out / "dolphin.wav")
    if not theirs.any():
        sys.exit("Dolphin stayed silent: try --hle")
    print("  time  centre  sides | " + "  ".join(f"{hz} Hz" for hz in BANDS[:-1]))
    for t in range(
        0, int(min(len(ours) / rate, len(theirs) / their_rate)) - WINDOW, 30
    ):
        a = levels(ours[t * rate : (t + WINDOW) * rate], rate)
        b = levels(theirs[t * their_rate : (t + WINDOW) * their_rate], their_rate)
        print(f"{t:4} s  " + "  ".join(f"{x:5.2f}" for x in a / np.maximum(b, 1)))


if __name__ == "__main__":
    main()
