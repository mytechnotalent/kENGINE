#!/bin/sh
# Start the real program with a user folder of its own and ask it for the mods.
# No window opens. The real user folder is never touched.
set -eu
HOUSE=$PWD/build/modrun
rm -rf "$HOUSE" && mkdir -p "$HOUSE"
case $(uname -s) in
Darwin) USER_FOLDER="$HOUSE/Library/Application Support/kENGINE" ;;
Linux) USER_FOLDER="$HOUSE/.local/share/kENGINE" ;;
*) USER_FOLDER="$HOUSE/kENGINE" ;;
esac

ask() { env HOME="$HOUSE" XDG_DATA_HOME= APPDATA="$HOUSE" ./kengine --mods 2>&1; }

fail() {
  echo "mod run: $*"
  exit 1
}

ask | grep -q "^replaced: 0 of" || fail "mods out of nowhere"
mkdir -p "$USER_FOLDER/mods/swap/sfx"
cp assets/sfx/boom.ogg "$USER_FOLDER/mods/swap/sfx/click.ogg"
ln -s "$PWD/changes.txt" "$USER_FOLDER/mods/swap/tiles.png"
ask >build/modrun.txt
cat build/modrun.txt
grep -q "assets/sfx/click.ogg <- swap/sfx/click.ogg" build/modrun.txt ||
  fail "the sound is not replaced"
grep -q "mod swap: tiles.png is a link" build/modrun.txt ||
  fail "the link is not refused"
grep -q "replaced: 1 of" build/modrun.txt || fail "wrong number of files"
