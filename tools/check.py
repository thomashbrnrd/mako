#!/usr/bin/env python3
"""Checks a change to the engine, from its build to a real game: one line per step, and the end of the log of what fails.

python3 tools/check.py [ID ...]   # with these games (default: GOME01, the quickest to compile); "all": every one tested

Only these games are compiled again, when the engine no longer suits them (tools/rebuild.py).
"""

import subprocess
import sys
import time

from games import ENGINE, ROOT, keep_display_on
from rebuild import COMPILER

sys.path.insert(0, str(ROOT / "tests/regression"))
import test_games

LOGS = ROOT / "build" / "check"
DEMO = LOGS / "demo"
PYTHON = sys.executable


def step(name, *commands):
    start, log = time.time(), LOGS / f"{name.replace(' ', '-')}.txt"
    with open(log, "w") as out:
        for command in commands:
            code = subprocess.run(
                command, check=False, cwd=ROOT, stdout=out, stderr=subprocess.STDOUT
            ).returncode
            if code:
                break
    print(f"{'FAIL' if code else 'ok  '} {name} ({time.time() - start:.0f} s)")
    if code:
        lines = log.read_text(errors="replace").splitlines()
        print(*(line[:200] for line in lines[-25:]), f"all of it: {log}", sep="\n")
    sys.stdout.flush()
    return not code


def main():
    keep_display_on()
    tests = {c.game_id: c.__name__ for c in test_games.GameTests.__subclasses__()}
    games = sys.argv[1:] or ["GOME01"]
    if games == ["all"]:
        games = list(tests)
    if unknown := [g for g in games if g not in tests]:
        sys.exit(f"no test for {unknown}: {', '.join(tests)}")
    DEMO.mkdir(parents=True, exist_ok=True)
    good = step("style", ["tools/format.sh", "--check"])
    if not step("engine and games", [PYTHON, "tools/rebuild.py", *games]):
        sys.exit(1)
    programs = (
        "test_sem",
        "test_effects",
        "test_dolphin",
        "test_fiber",
        "test_sides",
        "test_remote",
    )
    good &= step(
        "tests",
        ["cmake", "--build", ENGINE, "--target", *programs],
        ["ctest", "--test-dir", ENGINE, "--output-on-failure"],
    )
    compiler, library = COMPILER / "bin/mako-cc", DEMO / "game.lib"
    good &= step(
        "our disc",
        [PYTHON, "tests/demo_disc.py", DEMO],
        [ENGINE / "recomp/ppcrecomp", "emit", DEMO / "demo.iso", DEMO / "gen"],
        [compiler, compiler.with_name("mako-cc-files"), DEMO / "gen", library],
        [
            PYTHON,
            "tests/show_demo.py",
            ENGINE / "runtime/ppcrun_native",
            DEMO,
            *("--code", library),
        ],
    )
    names = [tests[g] for g in games]
    good &= step("real games", [PYTHON, test_games.__file__, *names])
    sys.exit(not good)


if __name__ == "__main__":
    main()
