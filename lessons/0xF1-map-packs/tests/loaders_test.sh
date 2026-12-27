#!/bin/sh
# Every picture and sound must be loaded through mods_file, or a mod could not
# replace it. The checks in selfcheck.c and modcheck.c look at files directly.
set -eu
bad=$(grep -nE 'Load(Texture|Sound)\(' src/*.c | grep -v 'mods_file(' || true)
[ -z "$bad" ] || { echo "loaded without mods_file: $bad"; exit 1; }
echo "loaders: every picture and sound asks the mods first"
