# Lesson 0xE9 - Build Script

> **Before you start:** [Lesson 0xE8 - Package Manifest](chapter-0xE8-package-manifest.md)
>
> **Goal:** making a release by hand means a dozen steps, and one forgotten step ends up at the player. We write them down as a script that builds, tests, packs and even tries the package, and stops at the first problem. By the end you will be able to make a release with one command, and to show that two builds of the same source are equal to the last byte.
>
> **Files:** [`lessons/0xE9-build-script/`](../lessons/0xE9-build-script/)

Controls: `Up`, `Down`, `Enter` and `Escape` in menus, `Left` and `Right` for options. In a level `W` `A` `S` `D` walk, the mouse or the arrow keys look, left mouse button or left `Ctrl` fires, `E` opens doors, `1` to `4` choose a weapon, `Escape` pauses. `F3` shows and hides the measurements.

## What you need

- Lesson `0xE8` (package manifest) finished
- `tar`, `gzip` and `sed`, which macOS and Linux bring along
- `clang-format` for the format check

## New words

| Word | Meaning |
| --- | --- |
| release | a version that you hand to other people |
| build script | a file with the commands that make a release |
| shell | the program that reads commands, in a terminal or from a file |
| archive | many files packed into one |
| to stage | to put together everything that belongs into a package |
| repeatable | the same input always gives the same output |
| timestamp | the date and time a file was last changed |
| SHA-256 | a checksum with 256 bits that nobody can fake with known methods |
| smoke test | a quick test whether a program starts at all |

## People forget, scripts do not

This is what making a release by hand looks like: delete old files, build, look for warnings, run the tests, check the manifest, make a folder, copy the program, copy 35 assets, leave out what does not belong there, write the release notes, pack, unpack somewhere else, start it, calculate a checksum.

You can do that once. At the fifth release you are tired and skip the tests "only today". A script is never tired. It also is the best description of the process, because it cannot be out of date: if it were wrong, it would not work.

## Stop at the first problem

A shell normally goes on after an error. That is dangerous here: when the build fails, an **old** program may still be lying there, and it would be packed happily. The line `set -eu` changes that. With `e` the script ends when a command fails, with `u` when it uses a variable that was never set.

And one line more makes sure that no half-finished package survives:

```sh
trap '[ $? -eq 0 ] || rm -f "$OUT/$NAME.tar.gz"' EXIT
```

`trap ... EXIT` says: whatever happens, do this at the end. If the exit code `$?` is not 0, the archive is deleted. So the rule is simple to remember: **if there is a package, everything went well.**

## Try what you ship

The tests check the program in your folder. The player gets the archive. Those are two different things, and the mistakes between them are the embarrassing ones: a forgotten file, a program that may not be started.

So the script unpacks the archive into an empty folder and checks it with the manifest. Then it wants to start the game. But how do you start a game from a script without a window, and without a person to close it?

The last lesson helps. We remove one map from the unpacked copy and start the program. It has to answer `missing: assets/maps/level1.json` and return 1. If it does, we know that the program from the archive starts, finds its libraries, reads its files and tells the truth. That is a smoke test.

It does **not** prove that the window opens and the game plays. For that somebody has to look, with the checklist from `0xDB`.

## The same package twice

If you build the same source twice, are the archives equal? Normally not. An archive stores for every file its date, its owner and its place in the list, and all of these change. The script removes the differences:

| What differs | What we do |
| --- | --- |
| order of the files | sort them by name |
| timestamps | give every file the same date |
| owner and group | write "root" and 0 for everybody |
| rights | 755 for folders and the program, 644 for the rest |
| date inside gzip | leave it out with `gzip -n` |

I ran the complete script twice, each time from an empty build folder. Both archives had the same SHA-256 checksum. The machine was a Mac Studio with an Apple M2 Max, 12 processor cores and 32 GB of memory, macOS 27.3.1, raylib 6.2, on December 26, 2026.

Why does that matter? You can prove which source a package was made from: anybody with the same source and the same tools can build it again and compare. With another version of the compiler or of raylib the program is different, and so is the checksum.

## What this package is not

Please do not send it to your friends yet. The program still uses the raylib library from Homebrew in its place on **your** disk:

```text
$ otool -L kengine
kengine:
	/opt/homebrew/opt/raylib/lib/libraylib.620.dylib (...)
	/usr/lib/libSystem.B.dylib (...)
```

On a Mac without raylib it does not start. It also has no icon and must be started from its own folder. The next lessons solve these problems one by one. The script stays, and gets more steps.

## The code

```text
build.sh             <- new: makes a release
tests/
  build_test.sh      <- new: tests the script
Makefile             <- changed: make release, one more test
```

No C file changes in this lesson.

These files did not change. Each one was explained in the lesson on the right:

| Files in `src/` | What they do | Lesson |
| --- | --- | --- |
| `json.h`, `json.c` | turns JSON text into values | `0x62` |
| `textfile.h`, `textfile.c` | reads a whole text file | `0x62` |
| `tiledmap.h`, `tiledmap.c` | reads a Tiled map | `0x62` |
| `sectors.h`, `sectors.c` | floor and ceiling heights per cell | `0x62` |
| `path.h`, `path.c` | shortest ways on a grid | `0x36` |
| `rng.h`, `rng.c` | random numbers from a seed | `0x0E` |
| `health.h`, `health.c` | health, armor and damage | `0x8A` |
| `ticker.h`, `ticker.c` | fixed steps from frame times | `0x0B` |
| `defs.h`, `defs.c` | tables of weapons, enemies and items | `0xC0` |
| `level.h`, `level.c` | a map in play: heights, collisions, sight | `0xC0` |
| `campaign.h`, `campaign.c` | the list of the six levels | `0xC0` |
| `sim.h`, `sim.c` | the whole state of a level and its step | `0xC1`, complete in `0xC6` |
| `player.h`, `player.c` | walking, looking, falling | `0xC1` |
| `mover.h`, `mover.c` | doors and lifts | `0xC1` |
| `lines.h`, `lines.c` | what happens when a line is used or crossed | `0xC1` |
| `world.h`, `world.c` | draws walls, floors and ceilings | `0xC1` |
| `item.h`, `item.c` | picking things up | `0xC2` |
| `sprites.h`, `sprites.c` | draws enemies and items | `0xC2` |
| `arms.h`, `arms.c` | weapons and ammunition | `0xC3` |
| `shot.h`, `shot.c` | bullets, rockets, fireballs | `0xC3` |
| `hud.h`, `hud.c` | status bar and weapon picture | `0xC3` |
| `view.h`, `view.c` | camera and the order of drawing | `0xC3` |
| `enemy.h`, `enemy.c` | what enemies do | `0xC4` |
| `audio.h`, `audio.c` | plays the sounds | `0xC5` |
| `bot.h`, `bot.c` | a program that plays | `0xC5` |
| `flow.h`, `flow.c` | the run through the levels | `0xC7` |
| `intro.h`, `intro.c` | the typed story | `0xC8` |
| `menu.h`, `menu.c` | moving through and drawing menus | `0xC8`, `0xC9` |
| `settings.h`, `settings.c` | the options and their file | `0xCA` |
| `binds.h`, `binds.c` | the keys and their file | `0xCB` |
| `codec.h`, `codec.c` | numbers to bytes and back, checksum | `0xCC` |
| `savegame.h`, `savegame.c` | the whole game as a file | `0xCC`, version in `0xDE` |
| `ending.h`, `ending.c` | results of a level and of the run | `0xCD` |
| `main.c` | calls `game_run` | `0xC0` |
| `game.h` | names `game_run` | `0xC0` |
| `polish.h`, `polish.c` | shaking, flashes, sparks and footsteps | `0xDA` |
| `polish_draw.h`, `polish_draw.c` | draws and plays them | `0xDA` |
| `notes.h`, `notes.c` | turns the changes into release notes | `0xDD` |
| `version.h` | the one version number | `0xDE` |
| `credits.h`, `credits.c` | names after the ending | `0xDF` |
| `shell.h`, `shell.c` | the screens and menus as one list | `0xCE`, credits in `0xDF` |
| `game.c` | the game loop | `0xCE`, this block |
| `stopwatch.h`, `stopwatch.c` | milliseconds on a steady clock | `0xE0` |
| `frametime.h`, `frametime.c` | average, slow and worst time | `0xE0` |
| `panel.h`, `panel.c` | lines of text over the picture | `0xE0` |
| `meter.h`, `meter.c` | measures the running game, `F3` | `0xE0`, grows until `0xE6` |
| `memuse.h`, `memuse.c` | most memory in use | `0xE1` |
| `laps.h`, `laps.c` | times of one job after the other | `0xE2` |
| `budget.h`, `budget.c` | the parts of a frame | `0xE3` |
| `prof.h`, `prof.c` | named zones that measure | `0xE4` |
| `shape.h`, `shape.c` | the level as triangles | `0xE5` |
| `goals.h`, `goals.c` | the limits the game keeps | `0xE6` |
| `review.h`, `review.c` | compares two measurements | `0xE7` |
| `manifest.h`, `manifest.c` | the list of all files | `0xE8` |

```sh
# build.sh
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
  said=$(cd "$OUT/try/$NAME" && ./kengine 2>&1) || code=$?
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
```

```sh
# tests/build_test.sh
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
sed 's/MINOR 0/MINOR 7/' src/version.h >other.h && mv other.h src/version.h
refused "the program was not built as version 1.7.0"

sh build.sh nonsense >/dev/null 2>&1 && fail "it accepts any word"
echo "build script: complete, repeatable, and strict"
```

In the `Makefile`:

```make
# Release target: build, test, pack and try
release:
	sh build.sh

# Test target: every test, the real program without some files, the script
test: $(TESTS) $(BIN) build/manifest build/relnotes
	@for t in $(TESTS); do ./$$t || exit 1; done
	@sh tests/missing_test.sh
	@sh tests/build_test.sh
```

## Build and run

```sh
make release
```

It takes about 27 seconds here, most of it for building and testing:

```text
== tools
== build and test with warnings as errors
== collect kengine-1.0.0-Darwin-arm64
every file is there
== pack
== try the package
every file is there
== checksum
e19afde67bce4b61480b6802f6c0528be4bb2c2c2c4af0a1daa4810b5427fed5  kengine-1.0.0-Darwin-arm64.tar.gz
== done: build/release/kengine-1.0.0-Darwin-arm64.tar.gz
```

Your checksum will be a different one if your compiler, raylib or system is different. Run it a second time and compare the two: they should be equal.

`sh build.sh pack` leaves out building and testing. Use it while you work on the script, never for a real release. `make test` adds one line:

```text
build script: complete, repeatable, and strict
```

`make clean` deletes the package together with the folder `build`.

## Line by line

### The head

`cd "$(dirname "$0")"` goes to the folder of the script, so it works from everywhere. `number` reads `version.h`: `sed` finds the line `#define VERSION_MAJOR 1` and prints what stands after the name. So the version still lives in one place only, as `0xDE` demanded. The name becomes `kengine-1.0.0-Darwin-arm64`: version, system and kind of processor.

### `step` and `stop`

`step` prints a headline. `stop` prints a message to standard error and ends with code 1.

### `check_tools`

It asks for every tool before the work begins. "tar is not installed" is a better message than a strange error five minutes later.

### `compile`

It deletes everything old, then builds and tests with warnings as errors. The long output goes to `build.log`. If something fails, the last 20 lines are shown and the file stays for you.

### `collect`

It stages the package. The loop reads the manifest line by line. `read -r _ _ path` splits a line into three words, and `_` is a name for "I do not need this". Because the manifest decides what is copied, a forgotten sketch or a backup file in `assets` can never get into a release. Then come the release notes from `0xDD`. The program `relnotes` was compiled with the version inside. If the notes do not contain the version from `version.h`, somebody changed the number and did not build again, and the script stops.

### `pack`

It removes the differences from the table above. `touch -t` sets the timestamp, and `TZ=UTC` makes sure that it means the same moment in every time zone. macOS and Linux have different versions of `tar` with different words for "no owner", so the script asks which one it is. I could only run the one of macOS.

### `try`

It unpacks, checks, removes a map and starts the program, as described above. `|| code=$?` catches the exit code. Without it `set -e` would end the script, because the program fails on purpose.

### `checksum`

`shasum` on a Mac, `sha256sum` on most Linux systems. The result is stored beside the archive, so that people can check their download.

### The end of the script

Without a word it does everything, with `pack` only the second half, and any other word is an error.

### `tests/build_test.sh`

It copies everything into `build/build_test` and works there. It compares the content of the archive with the manifest plus three more files. It packs twice, with a second between and a changed timestamp, and compares the checksums. Then `refused` breaks one thing at a time and expects that the script fails, gives the right reason and leaves no package.

## Under the hood

- **Why a shell script and not the `Makefile`?** `make` is good at "what has to be built again?". A release is a fixed sequence of steps, and a script reads like one. The target `make release` calls it, so you do not have to remember a second command.
- **Why two kinds of checksums?** The CRC-32 in the manifest finds accidents and is quick to calculate. SHA-256 also withstands somebody who wants to cheat.
- **Does `make test` call the script, and the script `make test`?** Yes, but not in a circle: the test calls `sh build.sh pack`, and that word leaves out building and testing.
- **Windows.** The script needs a shell such as the one of MSYS2. I did not try it there.

## Testing

`tests/build_test.sh` runs with `make test` and opens no window. It checks:

- the archive contains exactly the files of the manifest, the manifest itself, the program and the release notes
- packing twice gives the same checksum
- a changed picture is refused, and the reason names it
- a program that does not answer as it should is refused
- a version number that does not fit the built program is refused
- after each refusal there is no package
- an unknown word is an error

I broke it by deleting the line with `touch -t`: "two packages differ". The test also found a mistake of mine. In the first version you could change the version number, forget to build, and get the old program in a package with the new name. The check with the release notes is the answer to that.

## Common mistakes

- **Packing by hand "only this once".** That is the release with the missing file.
- **Leaving out `set -e`.** The script then packs whatever is there.
- **Copying the whole folder.** Your notes and saves travel with it. Copy what the manifest says.
- **Testing only your own folder.** Unpack the archive and try that one.
- **Trusting a check that never failed.** Break something and look.

## Checkpoint

Before moving on, check that you can say yes to each line:

- `make release` ends with "done" and a file in `build/release`.
- Two runs give the same checksum.
- You can explain what the smoke test proves and what it does not.
- You can say why the package does not run on a Mac without raylib.

## Exercises

1. The build fails in the middle. Which steps still run, and is there a package afterwards?
2. Put a file `notes.txt` into `assets` and make a release. Is it in the archive? Why?
3. Add a step that prints the size of the archive and stops when it is larger than 5 MB.
4. Change `DATE` and compare the checksums. What did you learn about the archive?

## Answers

1. None. `compile` calls `stop`, the `trap` deletes a package if there is one, and the exit code is 1.
2. No. Only files from the manifest are copied, and the tool that writes it takes png, ogg and json.
3. `size=$(wc -c <"$OUT/$NAME.tar.gz")` gives the bytes, and `[ "$size" -le 5242880 ] || stop "too large"` checks them. Ours has about 162 KB.
4. The checksum changes although every file has the same content. The archive stores more than contents.

## What you learned

- A script is the memory of your release process.
- Stop at the first error and leave nothing half-finished behind.
- Test the package, not only the folder.
- Order, dates and owners must be fixed to make a package repeatable.
- One source for the version, one list for the files.

## Next

[Lesson 0xEA - App Bundle](chapter-0xEA-app-bundle.md): the script stays, and the game becomes an app with an icon that starts with a double-click.
