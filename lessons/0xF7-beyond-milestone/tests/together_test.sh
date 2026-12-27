#!/bin/sh
# One player, one home folder, and everything of this block at once: mods, map
# packs, a demo, an old save, the second game and the reference. The programs
# are the finished ones. No window opens, and the real home is never touched.
set -eu

TOP=$PWD
HOME=$TOP/build/together
export HOME XDG_DATA_HOME= APPDATA="$HOME"
rm -rf "$HOME" && mkdir -p "$HOME/elsewhere"
case $(uname -s) in
Darwin) FOLDERS="$HOME/Library/Application Support" ;;
Linux) FOLDERS="$HOME/.local/share" ;;
*) FOLDERS="$HOME" ;;
esac
MINE="$FOLDERS/kENGINE"
SAID="$HOME/said.txt"

fail() {
  echo "together: $*"
  sed 's/^/  /' "$SAID"
  exit 1
}

# ask <code> <words>: the game must answer with this exit code.
ask() {
  want=$1 code=0
  shift
  ./kengine "$@" >"$SAID" 2>&1 || code=$?
  [ "$code" -eq "$want" ] || fail "$* gave code $code, not $want"
}

# says <text>: the last answer must hold this.
says() { grep -qF -- "$1" "$SAID" || fail "missing: $1"; }

# The programs move into a folder that has nothing to do with the source code.
cp -R kengine lantern assets "$HOME/elsewhere"
cd "$HOME/elsewhere"

ask 0 --check
says "demo: The demo has ended"
says "check: ok"
[ -z "$(ls "$MINE")" ] || fail "the check left something behind"

# Two mods: a good one, and a spy that wants to show a file from outside.
echo "secret" >"$HOME/secret.txt"
mkdir -p "$MINE/mods/loud/sfx" "$MINE/mods/spy"
cp assets/sfx/boom.ogg "$MINE/mods/loud/sfx/click.ogg"
ln -s "$HOME/secret.txt" "$MINE/mods/spy/tiles.png"
ask 0 --mods
says "assets/sfx/click.ogg <- loud/sfx/click.ogg"
says "mod spy: tiles.png is a link"
says "replaced: 1 of"

# Two packs: a copy of the good one, and a spy.
mkdir -p "$MINE/packs/spy"
cp -R assets/packs/annex "$MINE/packs/mine"
printf 'kengine-pack 1\nname Spy\nlevel ../../../secret.txt 30 Boo\n' \
  >"$MINE/packs/spy/pack.cfg"
ask 1 --packs
says "pack mine: The Annex"
says "pack spy: line 3: level has a name that is not allowed"
says "packs: 3, cannot be played: 1"

# A demo of level 2. It is refused as long as a mod changes that map.
(cd "$TOP" && ./build/botdemo "$MINE/last.dem" 2 >/dev/null)
ask 0 --demo
says "level 2, skill 1: 3155 steps"
says "demo: The demo has ended"
mkdir "$MINE/mods/loud/maps"
{ cat assets/maps/level2.json && echo; } >"$MINE/mods/loud/maps/level2.json"
ask 1 --demo
says "The map of the demo was changed"
rm -r "$MINE/mods/loud/maps"
ask 0 --demo

# A save of version 1.0.0 is converted once, and the old file stays.
cp "$TOP/tests/data/slot-v1.sav" "$MINE/slot1.sav"
ask 0 --saves
says "slot 1: The Cisterns, 1500 steps, 9 kills"
says "slot 2: This slot is empty"
cmp "$TOP/tests/data/slot-v1.sav" "$MINE/slot1.sav.v1"
cp "$MINE/slot1.sav" "$HOME/new.sav"
ask 0 --saves
cmp "$HOME/new.sav" "$MINE/slot1.sav"
head -c 9999 "$HOME/new.sav" >"$MINE/slot2.sav"
ask 1 --saves
says "slot 2: This save is damaged"

# The second game keeps to itself.
ls -R "$MINE" >"$HOME/before.txt"
./lantern --check >"$SAID" 2>&1 || fail "the second game failed"
says "caves won"
ls -R "$MINE" | cmp - "$HOME/before.txt"

# The reference fits to the headers.
cd "$TOP"
./build/apidoc "$HOME/api.md" "$@" >"$SAID"
cmp docs/api.md "$HOME/api.md"
echo "together: mods, packs, a demo, an old save, two games and a reference"
