#!/usr/bin/env python3
"""Writes the overall figures of docs/README.md, which is also the site's home page, from docs/games.json.

    python3 tools/readme.py     # after changing docs/games.json by hand; saving a measure does it

They sit between <!-- games --> and <!-- /games -->. The figures of each game are on docs/games.html.
"""

import json
import re
import statistics
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def average(scenes, key):
    """How much more or less than Dolphin, as in docs/games.html."""
    change = round(
        100 * (statistics.mean(s["ours"][key] / s["dolphin"][key] for s in scenes) - 1)
    )
    return f"{change:+}%".replace("-", "−")


def overall(games):
    count = [g["state"] for g in games].count
    # The last scene is the heaviest, as in docs/site.js.
    speeds = [
        [s for name, s in g["speed"]["values"].items() if name != "unlimited"]
        for g in games
        if "speed" in g
    ]
    scenes = [s[-1] for s in speeds if s]
    return f"""- **{count("Playable")} games playable**<br>Out of {len(games)} tried as native programs; {count("In game")} more get into the game. There are still flaws to fix.
- **{average(scenes, "cpu_mj_per_frame")} processor energy**<br>For each frame, compared with Dolphin: the average of the {len(scenes)} games measured.
- **{average(scenes, "instructions_per_frame")} processor instructions**<br>For each frame too, in the same {len(scenes)} games."""


def update(root=ROOT):
    games = list(json.loads((root / "docs" / "games.json").read_text()).values())
    readme = root / "docs" / "README.md"
    text, found = re.subn(
        "(<!-- games -->\n).*?(<!-- /games -->)",
        lambda m: f"{m[1]}\n{overall(games)}\n\n{m[2]}",
        readme.read_text(),
        flags=re.DOTALL,
    )
    assert found == 1, "README.md: no place for the figures"
    readme.write_text(text)


if __name__ == "__main__":
    update()
