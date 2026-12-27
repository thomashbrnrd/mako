#!/usr/bin/env python3
"""Builds the engine, once for every game, and compiles the games whose code it no longer fits.

python3 tools/rebuild.py [ID …]            # the engine, then these games (default: every one known), if needed
python3 tools/rebuild.py --check           # only says which ones are to compile again
python3 tools/rebuild.py --linked ID …     # the game and the engine in one program: to compare, to record a profile, to install an app

As in Mako: ppcrecomp translates the game to C, mako-cc (compiler/) makes a library of it, the engine loads it (--code).
A change to the runtime or to Aurora needs no game compiled again.
"""

import hashlib
import os
import subprocess
import sys
import time
from pathlib import Path

from games import ENGINE, GAMES, ROOT, linked_build, loaded_code, paths, translation

EXTERNAL = Path.home() / "dev" / "_ext"
AURORA = Path(os.environ.get("AURORA_DIR", EXTERNAL / "aurora"))
LLVM = EXTERNAL / "llvm"
COMPILER = EXTERNAL / "llvm-build"
PROFILES = ROOT / "build" / "profiles"


def run(*command):
    subprocess.run(command, check=True, stdout=subprocess.DEVNULL)


def configure(build, *settings):
    run(
        *("cmake", "-S", ROOT, "-B", build, "-G", "Ninja"),
        *("-DCMAKE_BUILD_TYPE=Release", f"-DAURORA_DIR={AURORA}", *settings),
    )


def engine_profile():
    """What runs often in the engine, whatever the game: the games' recordings together (tools/record_profile.py)."""
    merged = PROFILES / "engine.profdata"
    games = [p for p in PROFILES.glob("*.profdata") if p != merged]
    if games and not (
        merged.exists()
        and merged.stat().st_mtime > max(p.stat().st_mtime for p in games)
    ):
        run("xcrun", "llvm-profdata", "merge", "-o", merged, *games)
    return merged if games else ""


def build_engine():
    profile = f"-DPPC_PROFILE={engine_profile()}"
    if (
        not (ENGINE / "CMakeCache.txt").exists()
        or profile.split("=")[1] not in (ENGINE / "CMakeCache.txt").read_text()
    ):
        configure(ENGINE, profile)
    run("cmake", "--build", ENGINE, "--target", "ppcrecomp", "ppcrun", "ppcrun_native")
    run(ROOT / "compiler/build.sh", LLVM, COMPILER)


def code_version():
    """What translates and compiles games, and what they expect of the engine: another version, another library."""
    files = COMPILER / "bin/mako-cc-files"
    sources = [
        ENGINE / "recompiler.txt",
        ROOT / "compiler/main.cpp",
        ROOT / "compiler/get_llvm.sh",
        *sorted(p for p in files.rglob("*") if p.is_file()),
    ]
    return hashlib.sha256(b"".join(p.read_bytes() for p in sources)).hexdigest()[:16]


def up_to_date(game):
    made_by = translation(game) / "code.txt"
    return made_by.exists() and made_by.read_text() == code_version()


def translate(game):
    iso, dol, _, _ = paths(game)
    modules = [
        arg for m in GAMES.get(game, {}).get("modules", []) for arg in ("--module", m)
    ]
    gen = translation(game)
    source = iso if modules else dol
    run(
        *(ENGINE / "recomp/ppcrecomp", "emit", source, gen),
        *(*modules, *loaded_code(game)),
    )
    return gen


def rebuild(game):
    gen = translate(game)
    made_by = gen / "code.txt"
    made_by.unlink(missing_ok=True)
    run(COMPILER / "bin/mako-cc", COMPILER / "bin/mako-cc-files", gen, gen / "game.lib")
    made_by.write_text(code_version())


def rebuild_linked(game):
    gen, build = translate(game), linked_build(game)
    if not (build / "CMakeCache.txt").exists():
        configure(build, f"-DPPC_GEN_DIR={gen}", f"-DPPC_DISC={paths(game)[0]}")
    # "game" is the one that Mako loads
    mac = ["game"] if sys.platform == "darwin" else []
    run("cmake", "--build", build, "--target", "ppcrun", "ppcrun_native", *mac)


if __name__ == "__main__":
    words = sys.argv[1:]
    check, linked = "--check" in words, "--linked" in words
    named = [w for w in words if not w.startswith("--")]
    if linked and not named:
        sys.exit(__doc__)
    build_engine()
    known = [*GAMES, *(d.name for d in (ROOT / "build/games").glob("*"))]
    for game in named or dict.fromkeys(g for g in known if translation(g).exists()):
        start = time.time()
        if check:
            print(game, "up to date" if up_to_date(game) else "to rebuild")
        elif linked:
            rebuild_linked(game)
            print(f"{game} linked in {time.time() - start:.0f} s", flush=True)
        elif named or not up_to_date(game):  # named: it may have new loaded code
            rebuild(game)
            print(f"{game} compiled in {time.time() - start:.0f} s", flush=True)
