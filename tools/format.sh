#!/bin/sh
# Lays out the C++ and Python code (not the launcher's), or with --check only says what is not laid out.
# clang-format's result depends on its version: the one of .github/workflows/engine.yml.
cd "$(dirname "$0")/.." || exit 1
PATH="$PATH:/opt/homebrew/opt/llvm/bin"
cpp=$(git ls-files -co --exclude-standard compiler ppc recomp runtime tests | grep -E '\.(c|cpp|hpp|h|mm)$')
if [ "$1" = --check ]; then
  clang-format --dry-run --Werror $cpp
  a=$?
  ruff check tools tests
  b=$?
  ruff format --check tools tests
  exit $((a | b | $?))
fi
clang-format -i $cpp
ruff check --fix tools tests
ruff format tools tests
