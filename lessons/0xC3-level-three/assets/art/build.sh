#!/bin/sh
# Rebuild every picture from the scripts. Run it from the lesson folder.
set -e
ASE=${ASEPRITE:-/Applications/Aseprite.app/Contents/MacOS/aseprite}
for script in tiles enemies weapons items; do
  "$ASE" -b --script "assets/art/$script.lua"
done
for name in grunt hound imp gunner brute warlock boss pistol shotgun chaingun \
  launcher; do
  "$ASE" -b "assets/art/$name.aseprite" --sheet "assets/$name.png" \
    --sheet-columns 4
done
"$ASE" -b assets/art/items.aseprite --sheet assets/items.png --sheet-columns 13
