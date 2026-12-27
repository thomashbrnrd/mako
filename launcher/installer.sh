#!/bin/sh
# launcher/installer.sh MAKO_CC BUILD OUT: gathers in OUT what Mako installs games with: the recompiler, the compiler
# (compiler/build.sh, with the files beside it) and the engine that plays every game, both built in BUILD. With VCPKG_ROOT, for players:
# without Homebrew's libraries, and for every macOS that Mako supports. On Windows, in Git Bash, with VCPKG_ROOT and CC, CXX: Visual
# Studio's clang.
# To try it: OUT is ~/Library/Application Support/Mako/Installer.
set -e
root=$(cd "$(dirname "$0")/.." && pwd)
if [ "$(uname)" = Darwin ]; then
  triplet=arm64-osx engine=game sha256="shasum -a 256"
  libraries="-DCMAKE_IGNORE_PREFIX_PATH=/opt/homebrew;/usr/local -DCMAKE_OSX_DEPLOYMENT_TARGET=15.0"
  export PKG_CONFIG_LIBDIR=/nowhere  # it would find Homebrew's all the same
else
  triplet=x64-windows-static-md engine=ppcrun_native exe=.exe libraries= sha256=sha256sum
fi
if [ -n "$VCPKG_ROOT" ]; then
  "$VCPKG_ROOT/vcpkg" install zstd:$triplet --overlay-triplets="$root/launcher/triplets" >&2
  libraries="$libraries -DCMAKE_PREFIX_PATH=$VCPKG_ROOT/installed/$triplet"
else
  unset PKG_CONFIG_LIBDIR libraries
fi
cmake -S "$root" -B "$2" -G Ninja -DCMAKE_BUILD_TYPE=Release -DAURORA_DIR="${AURORA_DIR:-$HOME/dev/_ext/aurora}" $libraries >&2
cmake --build "$2" --target ppcrecomp $engine >&2
mkdir -p "$3"
rm -rf "$3/mako-cc-files" "$3/Licenses"
cp "$2/recomp/ppcrecomp$exe" "$1" "$3/"
if [ -n "$exe" ]; then
  cp "$2/runtime/ppcrun_native.exe" "$3/game.exe"
  cp "$2"/runtime/*.dll "$3/"
  tool() { "/c/Program Files (x86)/Microsoft Visual Studio/Installer/vswhere.exe" -latest -find "$1" | tail -1 | cygpath -u -f -; }
  runtime=$(tool 'VC\Redist\MSVC\*\x64\*.CRT\msvcp140.dll')
  cp "$(dirname "$runtime")"/*.dll "$3/"  # Microsoft's, which not every Windows has
  editbin=$(tool 'VC\Tools\MSVC\*\bin\Hostx64\x64\editbin.exe')
  mt=$(ls -d "/c/Program Files (x86)/Windows Kits/10/bin"/10*/x64/mt.exe | tail -1)
  for program in ppcrecomp mako-cc game; do  # accents in the names of files, and no black window
    MSYS_NO_PATHCONV=1 "$mt" -nologo -manifest "$(cygpath -w "$root/launcher/windows/Mako.manifest")" "-outputresource:$(cygpath -w "$3/$program.exe");#1" >&2
    MSYS_NO_PATHCONV=1 "$editbin" /nologo /subsystem:windows "$(cygpath -w "$3/$program.exe")" >&2
  done
else
  cp "$2/runtime/game.dylib" "$3/"
fi
cp -R "$(dirname "$1")/mako-cc-files" "$3/"
mkdir "$3/Licenses"
for source in "$2"/_deps/*-src "${AURORA_DIR:-$HOME/dev/_ext/aurora}" "$(dirname "$1")/../../llvm/llvm"; do
  name=$(basename "$source" -src)
  for file in "$source"/LICENSE* "$source"/COPYING*; do [ ! -f "$file" ] || cp "$file" "$3/Licenses/$name-$(basename "$file")"; done
done
cp "$root/LICENSE" "$3/Licenses/Mako.txt"
if [ -n "$VCPKG_ROOT" ]; then
  cp "$VCPKG_ROOT/installed/$triplet/share/zstd/copyright" "$3/Licenses/zstd.txt"
  # Aurora downloads these already built, without their licenses.
  curl -sfL --retry 5 --retry-all-errors https://raw.githubusercontent.com/encounter/dawn/HEAD/LICENSE -o "$3/Licenses/dawn-LICENSE"
  curl -sfL --retry 5 --retry-all-errors https://raw.githubusercontent.com/encounter/nod/HEAD/LICENSE-MIT -o "$3/Licenses/nod-LICENSE-MIT"
  if [ -n "$exe" ]; then
    curl -sfL --retry 5 --retry-all-errors https://raw.githubusercontent.com/libsdl-org/SDL/HEAD/LICENSE.txt -o "$3/Licenses/SDL3-LICENSE.txt"
    curl -sfL --retry 5 --retry-all-errors https://raw.githubusercontent.com/microsoft/DirectXShaderCompiler/HEAD/LICENSE.TXT -o "$3/Licenses/dxcompiler-LICENSE.TXT"
  fi
fi
# A game goes with what translated and compiled it: another version, and it is to install again.
cat "$2/recompiler.txt" "$root/compiler/main.cpp" "$root/compiler/get_llvm.sh" "$3"/mako-cc-files/*.* "$3"/mako-cc-files/include/* | $sha256 | cut -c 1-16 > "$3/version"
grep -q . "$3/version"
