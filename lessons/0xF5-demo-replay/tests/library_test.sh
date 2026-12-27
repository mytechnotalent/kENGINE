#!/bin/sh
# Look at the finished library from the outside: which names does it need, and
# which headers does it bring along? Then try to smuggle the game in.
set -eu

fail() {
  echo "library: $*"
  exit 1
}

# Every header of the library may include only headers that come with it.
for name in $(sed -n 's/^#include "\(.*\)"/\1/p' build/include/*.h | sort -u); do
  [ "$name" = raylib.h ] || [ -f "build/include/$name" ] ||
    fail "a public header needs $name"
done

# No name that the library looks for may be defined by the game.
nm -u build/libkengine.a | awk 'NF && !/:$/ {print $NF}' | sort -u >build/needs.txt
nm -g build/game/*.o | awk '$2 ~ /^[TDSBR]$/ {print $3}' | sort -u >build/game.txt
[ -s build/needs.txt ] && [ -s build/game.txt ] || fail "nm shows nothing"
both=$(comm -12 build/needs.txt build/game.txt)
[ -z "$both" ] || fail "it needs the game: $both"

# A module that asks for a header of the game must not compile.
mkdir -p build/smuggle
printf '#include "sim.h"\nint smuggled(void) { return SIM_DT > 0.0f; }\n' \
  >build/smuggle/bad.c
if ${CC:-cc} -std=c11 $1 -Ibuild/include -c build/smuggle/bad.c \
  -o build/smuggle/bad.o 2>build/smuggle/said.txt; then
  fail "a module with sim.h was compiled"
fi
grep -q "sim.h" build/smuggle/said.txt || fail "it failed for another reason"

modules=$(ar t build/libkengine.a | grep -c '\.o$')
headers=$(ls build/include | wc -l | tr -d ' ')
echo "library: $modules modules, $headers headers, nothing from the game"
