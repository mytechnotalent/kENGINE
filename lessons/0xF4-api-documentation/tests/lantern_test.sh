#!/bin/sh
# Run the finished second game without a window, in a home folder of its own.
set -eu

fail() {
  echo "second game: $*"
  exit 1
}

home=$PWD/build/lantern_home
mkdir -p "$home"
ask() { env HOME="$home" XDG_DATA_HOME= APPDATA="$home" ./lantern "$@"; }

ask --check || fail "the guide lost a cave"
ask --show 7 3 >build/cave1.txt
ask --show 7 3 >build/cave2.txt
cmp -s build/cave1.txt build/cave2.txt || fail "the same numbers, two caves"
[ "$(grep -c . build/cave1.txt)" -eq 14 ] || fail "a cave has 14 rows"
[ "$(tr -cd 'S' <build/cave1.txt | wc -c)" -eq 3 ] || fail "depth 3, 3 shades"

# Not one name of the first game may be inside.
nm -g build/game/*.o | awk '$2 ~ /^[TDSBR]$/ {print $3}' | grep -v '^_*main$' |
  sort -u >build/first.txt
nm lantern | awk 'NF == 3 {print $3}' | sort -u >build/second.txt
[ -s build/first.txt ] && [ -s build/second.txt ] || fail "nm shows nothing"
both=$(comm -12 build/first.txt build/second.txt)
[ -z "$both" ] || fail "it holds parts of the first game: $both"
echo "second game: complete, repeatable, and nothing from the first"
