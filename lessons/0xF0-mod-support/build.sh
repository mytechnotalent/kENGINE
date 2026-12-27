#!/bin/sh
# Make a release of the game: build it, test it, pack it, try the package.
#
#   sh build.sh         do everything
#   sh build.sh pack    only pack and try what is already built
#
# Any failure ends the script and leaves no package behind.
set -eu
cd "$(dirname "$0")"

# The version comes from the one place that knows it.
number() { sed -n "s/^#define VERSION_$1 //p" src/version.h; }
VERSION=$(number MAJOR).$(number MINOR).$(number PATCH)
NAME=kengine-$VERSION-$(uname -s)-$(uname -m)
OUT=build/release
STRICT="-std=c11 -O2 -Wall -Wextra -Wpedantic -Werror"
# Every file gets this date, so that equal files make equal packages.
DATE=202601010000

# A package exists only when all went well, whatever goes wrong.
trap '[ $? -eq 0 ] || rm -f "$OUT/$NAME.tar.gz"' EXIT

step() { echo "== $*"; }

stop() {
  echo "build: $*" >&2
  exit 1
}

check_tools() {
  step "tools"
  for tool in make tar gzip sed; do
    command -v "$tool" >/dev/null || stop "$tool is not installed"
  done
}

compile() {
  step "build and test with warnings as errors"
  make clean >/dev/null
  make CFLAGS="$STRICT" all test build/manifest build/relnotes >build.log 2>&1 ||
    { tail -20 build.log; stop "see build.log"; }
  rm build.log
}

# Copy the program and exactly the files of the manifest.
collect() {
  step "collect $NAME"
  rm -rf "$OUT" && mkdir -p "$OUT/$NAME/assets"
  cp kengine assets/manifest.txt "$OUT/$NAME"
  mv "$OUT/$NAME/manifest.txt" "$OUT/$NAME/assets"
  while read -r _ _ path; do
    mkdir -p "$OUT/$NAME/$(dirname "$path")"
    cp "$path" "$OUT/$NAME/$path"
  done <assets/manifest.txt
  ./build/relnotes >/dev/null || stop "changes.txt does not fit the version"
  grep -q "$VERSION" build/RELEASE_NOTES.md ||
    stop "the program was not built as version $VERSION"
  cp build/RELEASE_NOTES.md "$OUT/$NAME"
  ./build/manifest "$OUT/$NAME" || stop "assets do not fit the manifest"
}

# Same order, same date, same rights, no user name.
pack() {
  step "pack"
  find "$OUT/$NAME" -type d -exec chmod 755 {} +
  find "$OUT/$NAME" -type f -exec chmod 644 {} +
  chmod 755 "$OUT/$NAME/kengine"
  find "$OUT/$NAME" -exec env TZ=UTC touch -t "$DATE" {} +
  if tar --version | grep -q bsdtar; then
    nobody="--uid 0 --gid 0 --uname root --gname root"
  else
    nobody="--owner=root:0 --group=root:0"
  fi
  (cd "$OUT" && find "$NAME" -type f | LC_ALL=C sort >files.txt &&
    tar -cf "$NAME.tar" --format ustar $nobody -T files.txt &&
    gzip -n -9 "$NAME.tar" && rm files.txt)
}

# Unpack the package somewhere else, and start the program without one map. It
# has to complain, which proves that it starts at all, without a window.
try() {
  step "try the package"
  mkdir "$OUT/try" && tar -xzf "$OUT/$NAME.tar.gz" -C "$OUT/try"
  ./build/manifest "$OUT/try/$NAME" || stop "the package is damaged"
  rm "$OUT/try/$NAME/assets/maps/level1.json"
  code=0
  home=$PWD/$OUT/try/home # never the real one
  said=$(cd "$OUT/try/$NAME" &&
    env HOME="$home" XDG_DATA_HOME= APPDATA="$home" ./kengine 2>&1) || code=$?
  [ "$code" -eq 1 ] && [ "$said" = "missing: assets/maps/level1.json" ] ||
    stop "the packaged program answers $code: $said"
  rm -r "$OUT/try"
}

checksum() {
  step "checksum"
  (cd "$OUT" && if command -v shasum >/dev/null; then
    shasum -a 256 "$NAME.tar.gz"
  else
    sha256sum "$NAME.tar.gz"
  fi | tee "$NAME.sha256")
}

if [ "${1:-all}" = all ]; then
  check_tools
  compile
elif [ "$1" != pack ]; then
  stop "unknown word $1"
fi
collect
pack
try
checksum
step "done: $OUT/$NAME.tar.gz"
