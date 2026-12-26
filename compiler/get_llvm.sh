#!/bin/sh
# compiler/get_llvm.sh DIRECTORY: LLVM's official source, the parts that mako-cc needs (180 MB downloaded).
set -e
name=llvm-project-23.1.8.src
mkdir -p "$1"
cd "$1"
curl -sfLO https://github.com/llvm/llvm-project/releases/download/llvmorg-23.1.8/$name.tar.xz
[ "$(cmake -E sha256sum $name.tar.xz | cut -c1-64)" = 3c29e3e3f31b01df916fabbbf3590bb1901e6e88f96daa1891f9722a33916433 ]
tar xJf $name.tar.xz --strip-components 1 --exclude '*/test/*' --exclude '*/unittests/*' --exclude '*/mlgo-utils/*.py' \
  $name/llvm $name/clang $name/lld $name/cmake $name/third-party $name/libc $name/libunwind/include
rm $name.tar.xz
