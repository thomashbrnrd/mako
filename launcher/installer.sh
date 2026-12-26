#!/bin/sh
# launcher/installer.sh MAKO_CC BUILD OUT: gathers in OUT what Mako installs games with: the recompiler, the compiler
# (compiler/build.sh, with the files beside it) and the engine that plays every game, both built in BUILD.
# To try it: OUT is ~/Library/Application Support/Mako/Installer.
set -e
root=$(cd "$(dirname "$0")/.." && pwd)
cmake -S "$root" -B "$2" -G Ninja -DCMAKE_BUILD_TYPE=Release -DAURORA_DIR="${AURORA_DIR:-$HOME/dev/_ext/aurora}" >&2
cmake --build "$2" --target ppcrecomp game >&2
mkdir -p "$3"
cp "$2/recomp/ppcrecomp" "$2/runtime/game.dylib" "$1" "$3/"
rm -rf "$3/mako-cc-files"
cp -R "$(dirname "$1")/mako-cc-files" "$3/"
mkdir "$3/Licenses"
for source in "$2"/_deps/*-src "${AURORA_DIR:-$HOME/dev/_ext/aurora}" "$(dirname "$1")/../../llvm/llvm"; do
  name=$(basename "$source" -src)
  for file in "$source"/LICENSE* "$source"/COPYING*; do [ ! -f "$file" ] || cp "$file" "$3/Licenses/$name-$(basename "$file")"; done
done
cp "$root/LICENSE" "$3/Licenses/Mako.txt"
[ -z "$VCPKG_ROOT" ] || cp "$VCPKG_ROOT/installed/arm64-osx/share/zstd/copyright" "$3/Licenses/zstd.txt"
# A game goes with what translated and compiled it: another version, and it is to install again.
cat "$2/recompiler.txt" "$3"/mako-cc-files/*.* "$3"/mako-cc-files/include/* | shasum -a 256 | cut -c 1-16 > "$3/version"
# The games it is offered for: those checked on this engine. Not the Wii's yet, whose modules it would have to find.
python3 - "$root/docs/games.json" > "$3/games.txt" <<'PYTHON'
import json, sys
for game_id, game in json.load(open(sys.argv[1])).items():
    if game.get("state") == "Playable" and game_id.startswith("G"):
        print(game_id)
PYTHON
