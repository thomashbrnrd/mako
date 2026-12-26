#!/bin/sh
# launcher/installer.sh MAKO_CC BUILD OUT: gathers in OUT what Mako installs games with: the recompiler, the compiler
# (compiler/build.sh, with the files beside it) and the engine that plays every game, both built in BUILD. With VCPKG_ROOT, for players:
# without Homebrew's libraries, and for every macOS that Mako supports.
# To try it: OUT is ~/Library/Application Support/Mako/Installer.
set -e
root=$(cd "$(dirname "$0")/.." && pwd)
if [ -n "$VCPKG_ROOT" ]; then
  "$VCPKG_ROOT/vcpkg" install zstd:arm64-osx --overlay-triplets="$root/launcher/triplets" >&2
  libraries="-DCMAKE_PREFIX_PATH=$VCPKG_ROOT/installed/arm64-osx -DCMAKE_IGNORE_PREFIX_PATH=/opt/homebrew;/usr/local -DCMAKE_OSX_DEPLOYMENT_TARGET=15.0"
  export PKG_CONFIG_LIBDIR=/nowhere  # it would find Homebrew's all the same
fi
cmake -S "$root" -B "$2" -G Ninja -DCMAKE_BUILD_TYPE=Release -DAURORA_DIR="${AURORA_DIR:-$HOME/dev/_ext/aurora}" $libraries >&2
cmake --build "$2" --target ppcrecomp game >&2
mkdir -p "$3"
rm -rf "$3/mako-cc-files" "$3/Licenses"
cp "$2/recomp/ppcrecomp" "$2/runtime/game.dylib" "$1" "$3/"
cp -R "$(dirname "$1")/mako-cc-files" "$3/"
mkdir "$3/Licenses"
for source in "$2"/_deps/*-src "${AURORA_DIR:-$HOME/dev/_ext/aurora}" "$(dirname "$1")/../../llvm/llvm"; do
  name=$(basename "$source" -src)
  for file in "$source"/LICENSE* "$source"/COPYING*; do [ ! -f "$file" ] || cp "$file" "$3/Licenses/$name-$(basename "$file")"; done
done
cp "$root/LICENSE" "$3/Licenses/Mako.txt"
if [ -n "$VCPKG_ROOT" ]; then
  cp "$VCPKG_ROOT/installed/arm64-osx/share/zstd/copyright" "$3/Licenses/zstd.txt"
  # Aurora downloads these two already built, without their licenses.
  curl -sfL https://raw.githubusercontent.com/encounter/dawn/HEAD/LICENSE -o "$3/Licenses/dawn-LICENSE"
  curl -sfL https://raw.githubusercontent.com/encounter/nod/HEAD/LICENSE-MIT -o "$3/Licenses/nod-LICENSE-MIT"
fi
# A game goes with what translated and compiled it: another version, and it is to install again.
cat "$2/recompiler.txt" "$root/compiler/main.cpp" "$root/compiler/get_llvm.sh" "$3"/mako-cc-files/*.* "$3"/mako-cc-files/include/* | shasum -a 256 | cut -c 1-16 > "$3/version"
