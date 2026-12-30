#!/bin/sh
# compiler/build.sh LLVM_SOURCE BUILD: builds BUILD/bin/mako-cc from LLVM's source (compiler/get_llvm.sh), for this machine's processor.
set -e
here=$(cd "$(dirname "$0")" && pwd -P)
case $(uname -m) in arm64 | aarch64) target=AArch64 ;; *) target=X86 ;; esac
# Windows' own allocator makes the threads wait for each other.
case $(uname -s) in MINGW* | MSYS* | CYGWIN*) allocator=-DLLVM_ENABLE_RPMALLOC=ON ;; esac
cmake -S "$1/llvm" -B "$2" -G Ninja -DCMAKE_BUILD_TYPE=Release $allocator \
  -DLLVM_ENABLE_PROJECTS="clang;lld" -DLLVM_TARGETS_TO_BUILD=$target \
  -DLLVM_EXTERNAL_PROJECTS=mako_cc -DLLVM_EXTERNAL_MAKO_CC_SOURCE_DIR="$here" \
  -DLLVM_ENABLE_ZLIB=OFF -DLLVM_ENABLE_ZSTD=OFF -DLLVM_ENABLE_LIBXML2=OFF -DLLVM_ENABLE_Z3_SOLVER=OFF -DLLVM_ENABLE_LIBEDIT=OFF \
  -DLLVM_DISABLE_ASSEMBLY_FILES=ON -DLLVM_ENABLE_PLUGINS=OFF -DLLVM_ENABLE_BINDINGS=OFF -DLLVM_BUILD_TOOLS=OFF -DLLVM_BUILD_UTILS=OFF -DCLANG_BUILD_TOOLS=OFF -DLLD_BUILD_TOOLS=OFF \
  -DCLANG_ENABLE_STATIC_ANALYZER=OFF -DLLVM_INCLUDE_TESTS=OFF -DLLVM_INCLUDE_EXAMPLES=OFF -DLLVM_INCLUDE_BENCHMARKS=OFF -DLLVM_INCLUDE_DOCS=OFF \
  -DCLANG_INCLUDE_TESTS=OFF -DCLANG_INCLUDE_DOCS=OFF
cmake --build "$2" --target mako-cc
# What it needs beside it.
files=$2/bin/mako-cc-files
mkdir -p "$files/include"
cp "$here"/files/include/*.h "$here"/../ppc/*.h "$1"/clang/lib/Headers/stdint.h "$1"/clang/lib/Headers/stddef.h "$1"/clang/lib/Headers/__stddef_*.h "$files/include"
cp "$here"/files/game.c "$here"/files/libSystem.tbd "$here/../ppc/estimates.cpp" "$files"
