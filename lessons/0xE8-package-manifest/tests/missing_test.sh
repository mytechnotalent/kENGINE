#!/bin/sh
# Start the real program in a folder where files are missing or damaged. It must
# name the file and return a failure code. It never gets as far as a window.
set -eu

BOX=build/missing_test
rm -rf "$BOX" && mkdir -p "$BOX"
cp -R kengine assets "$BOX"
cd "$BOX"

# expect <text>: the program fails and says exactly this.
expect() {
  code=0
  said=$(./kengine 2>&1) || code=$?
  if [ "$code" -ne 1 ] || [ "$said" != "$1" ]; then
    echo "missing: wanted code 1 and '$1', got code $code and '$said'"
    exit 1
  fi
  echo "missing: code $code, $said"
}

mv assets/maps/level3.json kept
expect "missing: assets/maps/level3.json"
printf ' ' >assets/maps/level3.json
expect "changed: assets/maps/level3.json"
mv kept assets/maps/level3.json
rm assets/manifest.txt
expect "missing or damaged: assets/manifest.txt"
