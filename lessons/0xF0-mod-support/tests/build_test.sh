#!/bin/sh
# Test build.sh on what is already built: the package is complete, comes out the
# same twice, and is refused when something is wrong. Everything happens in a
# copy, so the files of the lesson are never touched.
set -eu

BOX=build/build_test
rm -rf "$BOX" && mkdir -p "$BOX/build" "$BOX/src"
cp -R assets kengine changes.txt build.sh "$BOX"
cp src/version.h "$BOX/src"
cp build/manifest build/relnotes "$BOX/build"
cd "$BOX"

fail() {
  echo "build script: $*"
  exit 1
}

sh build.sh pack >first.txt || fail "it does not pack"
package=$(echo build/release/kengine-*.tar.gz)
sum=$(echo build/release/kengine-*.sha256)
tar -tzf "$package" | sed 's|^[^/]*/||' | LC_ALL=C sort >packed.txt
{
  cut -d ' ' -f 3 assets/manifest.txt
  printf '%s\n' assets/manifest.txt kengine RELEASE_NOTES.md
} | LC_ALL=C sort >wanted.txt
cmp -s packed.txt wanted.txt || fail "wrong files in the package"

cp "$sum" first.sha256
sleep 1
touch assets/tiles.png
sh build.sh pack >/dev/null
cmp -s "$sum" first.sha256 || fail "two packages differ"

# refused <reason>: the script fails, says why and leaves no package.
refused() {
  code=0
  sh build.sh pack >refused.txt 2>&1 || code=$?
  [ "$code" -ne 0 ] || fail "it accepts: $1"
  grep -q "$1" refused.txt || fail "it does not say: $1"
  [ ! -e "$package" ] || fail "a package was left behind: $1"
}

cp assets/tiles.png kept.png
printf 'x' >>assets/tiles.png
refused "changed: assets/tiles.png"
cp kept.png assets/tiles.png
mv kengine good
printf '#!/bin/sh\nexit 0\n' >kengine
refused "the packaged program answers 0"
mv good kengine
sed 's/MINOR [0-9]*/MINOR 7/' src/version.h >other.h && mv other.h src/version.h
refused "the program was not built as version 1.7.0"

sh build.sh nonsense >/dev/null 2>&1 && fail "it accepts any word"
echo "build script: complete, repeatable, and strict"
