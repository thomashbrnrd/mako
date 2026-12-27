# Contributing to Mako

Thank you for your interest. You can help without writing any code: trying games is what Mako needs most, above all on Windows, where no real game has been checked yet.

## Report how a game runs

Look for your game in [the list](https://thomashbrnrd.github.io/mako/games.html), then [open an issue](https://github.com/thomashbrnrd/mako/issues/new) with:

- the game, its region (Europe, USA, Japan) and the format of the file (.iso, .gcm, .rvz);
- the version of Mako, shown in its settings, and your computer (Mac or PC, processor, graphics card, system version);
- how far you got, and what went wrong: what you did just before, what you saw or heard, and whether it happens each time;
- a screenshot if the picture is wrong, and whether Dolphin shows the same thing.

A game that works well is worth an issue too. Never attach a game, or a file taken from one, and do not ask where to find games.

## Rules for the code

- **Nothing from a game in the repository**: no disc, program, texture, sound, video or translated code. The tests use a small disc of our own (`tests/demo_disc.py`).
- **No code from Dolphin**: it is under the GPL, and Mako under the MIT license. Compare with what Dolphin does, but do not copy how it is written.
- **Fix it for every game**: the engine imitates the console, so a fix should follow the hardware and not test for a game's ID.
- **Keep it simple**: the smallest change that works, one subject per pull request. For a large change, open an issue first.
- **Keep macOS and Windows working**: what depends on the system stays in its own file.

## Build and test

On a Mac with Apple silicon, Xcode's command line tools and Homebrew:

```sh
brew install cmake ninja sdl3 zstd llvm ruff
tools/get_aurora.sh ~/dev/_ext/aurora   # the graphics library, with our changes
```

**The engine**, without any game:

```sh
cmake -S . -B build/engine -G Ninja -DCMAKE_BUILD_TYPE=Release -DAURORA_DIR=$HOME/dev/_ext/aurora
cmake --build build/engine
ctest --test-dir build/engine --output-on-failure
```

**The launcher**: `launcher/build.sh`, then `open build/launcher/Mako.app`. Its page, `launcher/web/index.html`, also opens in a browser, with made-up games.

**A game you own**, with its disc in `~/roms/gamecube` or `~/roms/wii`:

```sh
brew install ffmpeg
compiler/get_llvm.sh ~/dev/_ext/llvm    # once; the first build of LLVM is long
python3 tools/try_game.py --list        # the discs found, with their IDs
python3 tools/try_game.py GALP01        # translates it, plays it blindly, and puts what it saw in build/games/GALP01/sheet.png
```

## Send a change

1. Lay out the code with `tools/format.sh` (engine and tools) or `launcher/check.sh --fix` (launcher).
2. Turn on the check of commit messages: `git config core.hooksPath tools/hooks`.
3. Write [conventional commits](https://www.conventionalcommits.org) in English, with their [gitmoji](https://gitmoji.dev):

   | Commit | For |
   | :-- | :-- |
   | `feat(mako): ✨ …` | something new for players |
   | `fix(mako): 🐛 …` | something repaired for players |
   | `perf(engine): ⚡️ …` | something faster |
   | `docs: 📝 …`, `test: ✅ …`, `refactor: ♻️ …`, `ci: 👷 …` | the rest |

   The first three publish a new version once they are on `main`, and their text becomes its release note: write what a player will notice, without technical words.
4. Open a pull request. Say what changes, and which games you tried it with. GitHub builds and tests it on Linux, macOS and Windows, depending on what it touches.

A picture that was wrong in a game should also get its own square on our test disc, so that it stays right.

## Find your way

[The architecture](docs/architecture.md) shows the parts and how they fit together. The other notes in `docs/` are in French: [the engine](docs/moteur.md), [the launcher](docs/lanceur.md), [the games tried](docs/compatibilite.md), [Windows and Linux](docs/portage-pc.md).

By contributing, you agree that your work is published under the [MIT license](LICENSE).
