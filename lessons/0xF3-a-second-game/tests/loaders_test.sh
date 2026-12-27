#!/bin/sh
# Every picture and sound must be loaded through mods_file, or a mod could not
# replace it. The library does not know mods: world_load gets the file from the
# game. The checks in selfcheck.c and modcheck.c look at files directly.
set -eu
files=$(ls src/*.c | grep -v 'src/world.c')
bad=$(grep -nE '(Load(Texture|Sound)|world_load)\(' $files | grep -v 'mods_file(' || true)
[ -z "$bad" ] || { echo "loaded without mods_file: $bad"; exit 1; }
echo "loaders: every picture and sound asks the mods first"
