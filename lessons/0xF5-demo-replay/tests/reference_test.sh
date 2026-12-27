#!/bin/sh
# Is the reference new, and does it hold every function of the library?
set -eu

fail() {
  echo "reference: $*"
  exit 1
}

# Written again, it must be the file that is in the folder already.
./build/apidoc build/api.md "$@" >build/apidoc.txt 2>&1 ||
  fail "$(cat build/apidoc.txt)"
cmp -s build/api.md docs/api.md || fail "docs/api.md is old, run make reference"

# The compiler knows best which functions there are. On macOS every name in an
# object file begins with one more _ than in the source.
dash=$([ "$(uname -s)" = Darwin ] && echo _ || echo)
nm -g build/libkengine.a | awk '$2 == "T" {print $3}' | sed "s/^$dash//" |
  sort -u >build/names.txt
[ -s build/names.txt ] || fail "nm shows nothing"
while read -r name; do
  grep -qxF "### \`$name\`" docs/api.md || fail "$name is not in it"
done <build/names.txt

# And the other way around: nothing is described that does not exist.
functions=$(sed -n 's/^reference: \([0-9]*\) functions.*/\1/p' build/apidoc.txt)
exist=$(grep -c . build/names.txt)
[ "$functions" -eq "$exist" ] || fail "$functions described, $exist exist"
echo "reference: up to date, all $exist functions are in it"
