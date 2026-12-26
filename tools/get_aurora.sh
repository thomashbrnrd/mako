#!/bin/sh
# Puts Aurora, at the version we use and with our changes, in DIRECTORY (new).
set -e
patch=$(cd "$(dirname "$0")/.." && pwd)/patches/aurora.patch
git clone -q https://github.com/encounter/aurora.git "$1"
git -C "$1" checkout -q f77492f
git -C "$1" apply "$patch"
