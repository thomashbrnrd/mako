"""Where each game's disc and builds are, shared by tests/regression and tools/drive.py.

Discs default to ~/roms/gamecube/...; override with PPC_ISO_<GAMEID>. One engine plays every game (ENGINE), with the
game's code beside its translation (tools/rebuild.py). PPC_LINKED=1 plays instead the builds that hold both, in
build/<dir>, and PPC_BUILD_<GAMEID> another one. Any other game is found by its disc's ID, and goes to build/games/<ID>.
"""

import json
import os
import subprocess
import sys
import time
from pathlib import Path

import readme

ROOT = Path(__file__).resolve().parents[1]
WII = ROOT / "build" / "discs"  # discs converted to RVZ by Dolphin (Wii), or unpacked
ROMS = Path.home() / "roms" / "gamecube"
ENGINE = ROOT / "build" / "engine"
CARDS = Path.home() / "Library" / "Application Support" / "ppcrecomp"

GAMES = {
    "GFEP01": {
        "iso": ROMS / "Fire Emblem - Path of Radiance (Europe) (En,Fr,De,Es,It).iso",
        "build": ROOT / "build" / "cmake",
    },
    "GM4P01": {
        "iso": ROMS / "Mario Kart - Double Dash!! (Europe) (En,Fr,De,Es,It).iso",
        "build": ROOT / "build" / "cmake-gm4",
    },
    "GOME01": {
        "iso": Path.home()
        / "roms"
        / "wii"
        / "Mario Power Tennis (USA) (Rev 1).nkit.iso",  # GameCube, NKit
        "build": ROOT / "build" / "cmake-gome",
    },
    "RMCP01": {  # Mario Kart Wii
        "iso": WII / "RMCP01.rvz",
        "build": ROOT / "build" / "cmake-rmc",
        "modules": [
            "rel/StaticR.rel@805102E0,809BD6E0"
        ],  # where the game loads it, and its bss
    },
    "RSBE01": {  # Super Smash Bros. Brawl
        "iso": Path.home()
        / "roms"
        / "wii"
        / "Super Smash Bros. Brawl (USA) (Rev 2).nkit.iso",
        "build": ROOT / "build" / "games" / "RSBE01" / "cmake",
        "modules": [
            "module/sora_melee.rel@8070A940,80B84DC0"
        ],  # always loaded there, unlike stages and characters
    },
    "RFEP01": {  # Fire Emblem: Radiant Dawn
        "iso": WII / "Fire Emblem - Radiant Dawn (Europe) (En,Fr,De,Es,It).rvz",
        "build": ROOT / "build" / "games" / "RFEP01" / "cmake",
    },
}


def keep_display_on():
    """A sleeping display hides the windows from the captures, and changes the load."""
    subprocess.Popen(["caffeinate", "-d", "-u", "-t", "5", "-w", str(os.getpid())])
    subprocess.Popen(["caffeinate", "-d", "-w", str(os.getpid())])


def is_wii(game_id):
    return game_id[0] in "RS"


def disc_id(disc):
    with open(disc, "rb") as f:
        head = f.read(0x5E)
    return head[0x58:] if head[:4] == b"RVZ\1" else head[:6]


def discs():
    """Every disc image of ROMS, of its neighbour for the Wii and of WII, whose converted discs win: ID -> path."""
    return {
        disc_id(p).decode("ascii", "replace"): p
        for folder in (ROMS, ROMS.with_name("wii"), WII)
        if folder.exists()
        for p in sorted(folder.iterdir())
        if p.suffix in (".iso", ".gcm", ".rvz")
    }


def linked_build(game_id):
    """The build that holds this game and the engine in one program."""
    default = ROOT / "build" / "games" / game_id / "cmake"
    return Path(
        os.environ.get(
            f"PPC_BUILD_{game_id}", GAMES.get(game_id, {}).get("build", default)
        )
    )


def translation(game_id):
    """Where the game's C is, and its library."""
    build = GAMES.get(game_id, {}).get(
        "build", ROOT / "build" / "games" / game_id / "cmake"
    )
    return build.with_name(build.name.replace("cmake", "gen"))


def player(game_id):
    """The command that plays a game, to complete with options."""
    iso, dol, runtime, _ = paths(game_id)
    if os.environ.get("PPC_LINKED") or f"PPC_BUILD_{game_id}" in os.environ:
        command, needed = [runtime / "ppcrun_native"], []
    else:
        library = translation(game_id) / "game.lib"
        command, needed = [ENGINE / "runtime" / "ppcrun_native"], [library]
    missing = [str(p) for p in (iso, dol, *command, *needed) if not p.exists()]
    if missing:
        sys.exit(f"missing: {', '.join(missing)} (python3 tools/rebuild.py {game_id})")
    return [*command, dol, "--disc", iso, *(["--code", *needed] if needed else [])]


def paths(game_id):
    """Returns (iso, dol, linked runtime directory) and the list of those that are missing."""
    if game_id not in GAMES:
        iso = Path(
            os.environ.get(f"PPC_ISO_{game_id}") or discs().get(game_id, ROMS / game_id)
        )
        runtime = linked_build(game_id) / "runtime"
        return (
            iso,
            iso,
            runtime,
            [p for p in (iso, runtime / "ppcrun_native") if not p.exists()],
        )
    g = GAMES[game_id]
    iso = Path(os.environ.get(f"PPC_ISO_{game_id}", g["iso"]))
    dol = ROOT / "build" / f"{game_id}.dol"
    if not dol.exists():
        dol = iso  # its main executable is read from it
    runtime = linked_build(game_id) / "runtime"
    missing = [
        p
        for p in (iso, dol, runtime / "ppcrun", runtime / "ppcrun_native")
        if not p.exists()
    ]
    return iso, dol, runtime, missing


def loaded_code(game_id):
    """The recompiler's arguments for the code the runtime saw this game load, if any (runtime/loaded_code.hpp)."""
    directory = CARDS / game_id / "code"
    return ["--loaded", directory] if directory.exists() else []


def save_result(game_id, kind, value):
    """Records a measure in docs/games.json, which the site and the README show."""
    path = ROOT / "docs" / "games.json"
    games = json.loads(path.read_text())
    games.setdefault(game_id, {})[kind] = {
        "date": time.strftime("%Y-%m-%d"),
        "values": value,
    }
    path.write_text(json.dumps(games, indent=1, ensure_ascii=False) + "\n")
    readme.update()
