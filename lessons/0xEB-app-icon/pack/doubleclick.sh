#!/bin/sh
# Let macOS open the app, as a double-click does, and show what it printed.
# Usage: sh pack/doubleclick.sh build/kENGINE.app
set -e
OUT="$PWD/build/open.txt"
rm -f "$OUT"

open -n -g --stdout "$OUT" "$1" --args --check
for i in 1 2 3 4 5 6 7 8 9 10; do
  grep -qs "^check:" "$OUT" && break
  sleep 1
done
cat "$OUT"
