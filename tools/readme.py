#!/usr/bin/env python3
"""Writes the figures of docs/README.md, which is also the site's home page, from docs/games.json.

    python3 tools/readme.py     # after changing docs/games.json by hand; saving a measure does it

They sit between <!-- games --> and <!-- /games -->. Every game is on docs/games.html.
"""

import json
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def change(scene, key):
    """How much more or less than Dolphin, as in docs/games.html."""
    ratio = scene["ours"][key] / scene["dolphin"][key]
    return f"{round(100 * (ratio - 1)):+}%".replace("-", "−")


def overall(games):
    playable = [g for g in games if g["state"] in ("Perfect", "Playable")]
    rows, fewer = [], 0
    for game in playable:
        scenes = game.get("speed", {}).get("values", {})
        # The last scene is the heaviest, as in docs/site.js.
        measured = [s for name, s in scenes.items() if name != "unlimited"]
        if measured:
            scene, key = measured[-1], "instructions_per_frame"
            fewer += scene["ours"][key] < scene["dolphin"][key]
            rows.append(
                f"| {game['name']} | {scene['ours'][key]} M | {scene['dolphin'][key]} M "
                f"| {change(scene, key)} | {change(scene, 'cpu_mj_per_frame')} |"
            )
    return "\n".join(
        [
            (
                f"Of the {len(games)} games tried, {len(playable)} are playable. Mako gives the processor less work than Dolphin "
                f"in {'each of them' if fewer == len(playable) else f'{fewer} of the {len(rows)} measured'}. The table gives the instructions needed "
                "for one frame, in each game's heaviest scene, and the difference in energy."
            ),
            "",
            "| Game | Mako | Dolphin | Difference | Energy |",
            "| :-- | --: | --: | --: | --: |",
            *rows,
        ]
    )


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
