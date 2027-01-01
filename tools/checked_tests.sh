#!/bin/sh
# Runs the tests of tests/ with undefined behaviour and memory errors detected, then shows which lines they reached.
#     tools/checked_tests.sh BUILD_DIR
set -e
cd "$(dirname "$0")/.."
# function: a translated function is C, called from C++, whose types differ.
flags="-fsanitize=address,undefined -fno-sanitize=function -fno-sanitize-recover=all -fprofile-instr-generate -fcoverage-mapping"
# The 4 GiB the guest's memory is laid out in do not suit the address sanitizer: plain memory instead.
cmake -S . -B "$1" -G Ninja -DCMAKE_BUILD_TYPE=Debug -DCMAKE_C_FLAGS="$flags -O1 -DPPC_MIRRORED_RAM=0" \
  -DCMAKE_CXX_FLAGS="$flags -O1 -DPPC_MIRRORED_RAM=0" >&2
cmake --build "$1" --target test_sem test_effects test_dolphin test_fiber test_sides test_remote >&2
rm -f "$1"/*.profraw
export ASAN_OPTIONS=detect_leaks=0 LLVM_PROFILE_FILE="$PWD/$1/%p.profraw"
"$1/recomp/ppcrecomp" emit "$1/tests/program.dol" "$1/program" >&2  # already done by the build, but not counted
ctest --test-dir "$1" --output-on-failure >&2
command -v llvm-cov >/dev/null || PATH="$PATH:$(dirname "$(xcrun -f llvm-cov)")"
llvm-profdata merge "$1"/*.profraw -o "$1/tests.profdata"
echo '```'
llvm-cov report "$1/tests/test_dolphin" -object "$1/tests/test_sem" -object "$1/tests/test_effects" -object "$1/tests/test_fiber" -object "$1/tests/test_remote" \
  -object "$1/recomp/ppcrecomp" \
  -instr-profile="$1/tests.profdata" ppc recomp runtime | awk 'NF > 9 { printf "%-28s %8s %8s\n", $1, $8 == "Lines" ? "lines" : $8, $10 }'
echo '```'
