# Lesson 0xE1 - Memory Use

> **Before you start:** [Lesson 0xE0 - Frame Time](chapter-0xE0-frame-time.md)
>
> **Goal:** every picture, sound and level has to live somewhere while the game runs. We find out how many megabytes that is, which part is the largest, and whether the game loses memory over time. By the end you will be able to calculate the size of a picture in memory, read the peak of a program, and catch a leak with a test.
>
> **Files:** [`lessons/0xE1-memory-use/`](../lessons/0xE1-memory-use/)

Controls: `Up`, `Down`, `Enter` and `Escape` in menus, `Left` and `Right` for options. In a level `W` `A` `S` `D` walk, the mouse or the arrow keys look, left mouse button or left `Ctrl` fires, `E` opens doors, `1` to `4` choose a weapon, `Escape` pauses. `F3` shows and hides the measurements.

## What you need

- Lesson `0xE0` (frame time) finished
- `clang-format` for the format check

## New words

| Word | Meaning |
| --- | --- |
| byte | eight bits, room for a number from 0 to 255 |
| kilobyte, KB | 1024 bytes here |
| megabyte, MB | 1024 KB, or 1,048,576 bytes |
| peak | the largest amount so far |
| leak | memory that a program asked for and never gives back |
| compressed | stored in fewer bytes by describing repetitions |
| sample | one measured height of a sound wave |
| sample rate | samples per second |

## A small file is not a small picture

`boss.png` has 10.4 KB on the disk. How much does it need in memory? PNG files are compressed: they say things like "400 black pixels" in a few bytes. The graphics card cannot work with such a description. It wants every pixel, and each pixel has four bytes: red, green, blue and how solid it is.

The sheet is 1024 pixels wide and 512 high:

```text
1024 * 512 * 4 bytes = 2,097,152 bytes = 2048 KB
```

From 10.4 KB to 2048 KB, almost two hundred times as much. A picture painted with many colors would have a larger file, and exactly the same size in memory. Only width and height count.

Sounds are similar. An OGG file is compressed. raylib unpacks it into samples in the format of the sound device: here two channels, left and right, with four bytes each. Our `secret.ogg` is 0.7 seconds long. At 44,100 samples per second that is

```text
0.7 * 44,100 * 2 * 4 bytes = 246,960 bytes = 241 KB
```

## What I measured

`make measure` prints this table after the frame times. The machine is a Mac Studio with an Apple M2 Max, 12 processor cores and 32 GB of memory, macOS 27.3.1, raylib 6.2, on December 26, 2026.

```text
most memory so far                            MB
program started                              3.8
graphics card connected                     14.7
pictures and level 5 loaded                 35.3
sound device opened                         41.3

in kilobytes                 on disk in memory
assets/items.png                   3.0     832.0
assets/launcher.png                4.1    2048.0
assets/chaingun.png                3.9    2048.0
assets/boss.png                   10.4    2048.0
assets/imp.png                     9.7    2048.0
assets/pistol.png                  3.3    2048.0
assets/grunt.png                   8.6    2048.0
assets/brute.png                   9.9    2048.0
assets/warlock.png                 8.3    2048.0
assets/tiles.png                   7.4    1024.0
assets/gunner.png                  8.9    2048.0
assets/shotgun.png                 4.4    2048.0
assets/hound.png                   5.3    2048.0
sum                               87.2   24384.0
assets/sfx/pistol.ogg              4.3      55.1
assets/sfx/empty.ogg               3.7      17.2
assets/sfx/step.ogg                3.9      27.6
assets/sfx/hurt.ogg                4.7      86.1
assets/sfx/teleport.ogg            5.0     206.7
assets/sfx/chaingun.ogg            4.0      34.5
assets/sfx/launcher.ogg            6.0     172.3
assets/sfx/boom.ogg                7.1     310.1
assets/sfx/pickup.ogg              4.6      68.9
assets/sfx/kill.ogg                5.8     172.3
assets/sfx/shotgun.ogg             5.6     144.7
assets/sfx/denied.ogg              5.0      86.1
assets/sfx/secret.ogg              5.2     241.2
assets/sfx/door.ogg                6.2     206.7
assets/sfx/hit.ogg                 3.9      34.5
assets/sfx/click.ogg               3.7      13.8
sum                               78.8    1877.7
whole level in play                0.0     111.9
  map                              0.0      77.9
  moving sectors                   0.0       1.5
  enemies and items                0.0      16.2
  steps to the player              0.0      16.0
```

Read it from the largest number down:

1. **Pictures: 24,384 KB, almost 24 MB.** They come from 87 KB of files.
2. **Sounds: 1878 KB.**
3. **A level in play: 112 KB.** All cells, doors, enemies and items of a level fit in less memory than one single second of stereo sound.

Many people guess the other way round, and would try to make the level smaller. If you ever have to save memory in this game, look at the pictures first. Halving width and height of the seven enemy sheets would save three quarters of 14 MB.

The upper table shows the whole program: 3.8 MB when it starts, 14.7 MB once it can talk to the graphics card, 41.3 MB with pictures, one level and an open sound device. The libraries for graphics and sound take a good part of it, and we cannot change that.

One detail surprised me. In an earlier run on the same day the sounds took 2044 KB instead of 1878. The files were the same. 2044 / 1878 is 1.088, and so is 48,000 / 44,100. Those are two common sample rates, so the computer was most likely playing through another sound output. The size of a sound in memory depends on the device it is made for.

**Not measured:** the peak of the real game in a real window. The display of my machine was off, and then macOS opens no window. The panel shows you that number: "memory ... MB at most".

## Losing a little, often

A leak is easy to miss. If a level forgot 512 KB each time it is loaded, you would not notice it in one evening. After 600 levels it would be 300 MB.

A test has more patience than we have. It loads all six levels once, reads the peak, loads them a hundred times more and reads the peak again. The difference on my machine: 0.0 MB. The game reads every level into the same memory as the last one, so nothing can pile up.

## The code

```text
src/
  memuse.h, memuse.c   <- new: asks the system for the peak
  meter.c              <- changed: one more line in the panel
tools/
  memory.c             <- new: the table
tests/
  memuse_test.c        <- new
Makefile               <- changed: one more tool for make measure
```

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

```c
// src/memuse.h
#ifndef MEMUSE_H
#define MEMUSE_H

#include <stddef.h>

/**
 * @brief Largest amount of memory the program has used so far
 *
 * @param none
 * @return bytes, 0 when the system does not tell
 */
size_t memuse_peak(void);

/**
 * @brief Bytes as megabytes
 *
 * @param bytes bytes
 * @return megabytes of 1024 * 1024 bytes
 */
float memuse_mb(size_t bytes);

#endif // MEMUSE_H
```

```c
// src/memuse.c
#ifndef _DEFAULT_SOURCE
#define _DEFAULT_SOURCE // Linux shows getrusage only then.
#endif
#include "memuse.h"
#ifdef _WIN32
#include <windows.h>
#include <psapi.h>
#else
#include <sys/resource.h>
#endif

#ifdef _WIN32
size_t memuse_peak(void) {
  PROCESS_MEMORY_COUNTERS c = {0};
  if (!K32GetProcessMemoryInfo(GetCurrentProcess(), &c, sizeof(c)))
    return 0;
  return c.PeakWorkingSetSize;
}
#else
// macOS counts in bytes, Linux in kilobytes.
#ifdef __APPLE__
#define UNIT 1
#else
#define UNIT 1024
#endif

size_t memuse_peak(void) {
  struct rusage u;
  return getrusage(RUSAGE_SELF, &u) == 0 ? (size_t)u.ru_maxrss * UNIT : 0;
}
#endif

float memuse_mb(size_t bytes) { return (float)bytes / (1024.0f * 1024.0f); }
```

```c
// src/meter.c
#include "meter.h"
#include "frametime.h"
#include "memuse.h"
#include "panel.h"
#include "raylib.h"

// Frame times of the last seconds.
static frametime_t frames;
// True while the panel is shown.
static bool shown;

void meter_frame(float ms) { frametime_add(&frames, ms); }

void meter_toggle(void) { shown = !shown; }

/**
 * @brief Write the frame times
 *
 * @param none
 * @return none
 */
static void draw_pace(void) {
  pace_t p = frametime_pace(&frames);
  panel_line(TextFormat("frame %.1f ms, %.0f per second", p.average,
                        pace_rate(p.average)));
  panel_line(TextFormat("slow %.1f ms, worst %.1f ms", p.slow, p.worst));
}

/**
 * @brief Write the memory
 *
 * @param none
 * @return none
 */
static void draw_memory(void) {
  panel_line(TextFormat("memory %.1f MB at most", memuse_mb(memuse_peak())));
}

void meter_draw(void) {
  if (!shown)
    return;
  panel_begin();
  draw_pace();
  draw_memory();
}
```

```c
// tools/memory.c
#include "canvas.h"
#include "memuse.h"
#include "sim.h"
#include "sprites.h"
#include "world.h"
#include <stdio.h>

// The largest level file.
#define LEVEL "assets/maps/level5.json"

// Level in play.
static sim_t sim;

/**
 * @brief Print one row in kilobytes
 *
 * @param name name
 * @param disk bytes on the disk
 * @param memory bytes in memory
 * @return none
 */
static void row(const char *name, size_t disk, size_t memory) {
  printf("%-28s %9.1f %9.1f\n", name, (double)disk / 1024.0,
         (double)memory / 1024.0);
}

/**
 * @brief Bytes of a picture after it was unpacked
 *
 * @param path file
 * @return bytes
 */
static size_t picture_size(const char *path) {
  Image i = LoadImage(path);
  size_t n = (size_t)GetPixelDataSize(i.width, i.height, i.format);
  return UnloadImage(i), n;
}

/**
 * @brief Bytes of a sound after it was unpacked for the sound device
 *
 * @param path file
 * @return bytes
 */
static size_t sound_size(const char *path) {
  Sound s = LoadSound(path);
  size_t frame = s.stream.channels * s.stream.sampleSize / 8;
  size_t n = s.frameCount * frame;
  return UnloadSound(s), n;
}

/**
 * @brief Print one file and add it to the sums
 *
 * @param path file
 * @param size function that unpacks one file
 * @param disk sum on the disk
 * @param memory sum in memory
 * @return none
 */
static void one(const char *path, size_t (*size)(const char *), size_t *disk,
                size_t *memory) {
  size_t d = (size_t)GetFileLength(path), m = size(path);
  row(path, d, m), *disk += d, *memory += m;
}

/**
 * @brief Print every file of one kind and their sum
 *
 * @param ending file name ending
 * @param size function that unpacks one file
 * @return none
 */
static void files(const char *ending, size_t (*size)(const char *)) {
  FilePathList l = LoadDirectoryFilesEx("assets", ending, true);
  size_t disk = 0, memory = 0;
  for (unsigned i = 0; i < l.count; ++i)
    one(l.paths[i], size, &disk, &memory);
  row("sum", disk, memory), UnloadDirectoryFiles(l);
}

/**
 * @brief Print the parts of a level in play
 *
 * @param none
 * @return none
 */
static void state(void) {
  row("whole level in play", 0, sizeof(sim));
  row("  map", 0, sizeof(sim.level.map));
  row("  moving sectors", 0, sizeof(sim.level) - sizeof(sim.level.map));
  row("  enemies and items", 0, sizeof(sim.ents));
  row("  steps to the player", 0, sizeof(sim.nav));
}

/**
 * @brief Print the most memory used so far
 *
 * @param when what has happened
 * @return none
 */
static void peak(const char *when) {
  printf("%-28s %19.1f\n", when, memuse_mb(memuse_peak()));
}

/**
 * @brief Load the pictures of the level and the largest map
 *
 * @param none
 * @return true on success
 */
static bool load(void) {
  return world_load() && sprites_load() && sim_load(&sim, LEVEL, 1);
}

/**
 * @brief Load what the game loads and look at the peak after each part
 *
 * @param none
 * @return true on success
 */
static bool grow(void) {
  peak("program started");
  bool ok = canvas_open();
  peak("graphics card connected");
  ok = ok && load();
  peak("pictures and level 5 loaded"), InitAudioDevice();
  return peak("sound device opened"), ok;
}

/**
 * @brief Show the growth, then every file and the level
 *
 * @param none
 * @return 0 on success
 */
int main(void) {
  puts("most memory so far                            MB");
  bool ok = grow();
  puts("\nin kilobytes                 on disk in memory");
  files(".png", picture_size), files(".ogg", sound_size), state();
  return CloseAudioDevice(), !ok;
}
```

```c
// tests/memuse_test.c
#include "campaign.h"
#include "memuse.h"
#include "sim.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

// One megabyte.
#define MB ((size_t)1024 * 1024)
// Rounds through the campaign.
#define ROUNDS 100

// Level in play.
static sim_t sim;

/**
 * @brief The unit is 1024 * 1024 bytes
 *
 * @param none
 * @return none
 */
static void test_unit(void) {
  assert(memuse_mb(0) == 0.0f && memuse_mb(MB) == 1.0f);
  assert(fabsf(memuse_mb(MB * 5 / 2) - 2.5f) < 0.001f);
}

/**
 * @brief Load the whole campaign many times
 *
 * @param rounds how many times
 * @return none
 */
static void load_all(int rounds) {
  for (int i = 0; i < rounds * CAMPAIGN_COUNT; ++i)
    assert(sim_load(&sim, CAMPAIGN[i % CAMPAIGN_COUNT].file, 1));
}

/**
 * @brief Loading levels again and again does not eat memory
 *
 * @param none
 * @return none
 */
static void test_no_leak(void) {
  load_all(1);
  size_t before = memuse_peak();
  load_all(ROUNDS);
  float grown = memuse_mb(memuse_peak() - before);
  printf("memory: %.1f MB more after %d rounds\n", grown, ROUNDS);
  assert(before > 0 && grown < 32.0f);
}

/**
 * @brief Write into every part of a block, so that it counts as used
 *
 * @param block block, volatile so that the compiler does not skip the work
 * @param size bytes
 * @return none
 */
static void touch(volatile char *block, size_t size) {
  for (size_t i = 0; i < size; i += 1024)
    block[i] = 1;
}

/**
 * @brief Memory counts once it is used, and the peak never goes down
 *
 * @param none
 * @return none
 */
static void test_peak(void) {
  size_t before = memuse_peak(), size = 64 * MB;
  char *block = malloc(size);
  assert(block != NULL), touch(block, size);
  size_t high = memuse_peak();
  free(block), assert(high >= before + 48 * MB && memuse_peak() >= high);
}

/**
 * @brief A level in play stays as small as its comment promises
 *
 * @param none
 * @return none
 */
static void test_state(void) {
  printf("memory: a level in play takes %zu bytes\n", sizeof(sim_t));
  assert(sizeof(sim_t) < 128 * 1024);
  assert(sizeof(sim_t) > sizeof(level_t) + sizeof(field_t));
}

int main(void) {
  test_unit(), test_no_leak(), test_peak(), test_state();
  puts("memory: every test passed");
  return 0;
}
```

In the `Makefile` one line is longer:

```make
MEASURE := build/frames build/memory
```

## Build and run

```sh
make run
make test
make measure
```

`make test` prints, among the lines you know:

```text
memory: 0.0 MB more after 100 rounds
memory: a level in play takes 114584 bytes
memory: every test passed
```

Do you want only the memory table? Run `./build/memory` after `make measure` has built it.

```sh
clang-format -i src/*.c src/*.h tests/*.c tools/*.c tools/*.h
```

## Line by line

### `memuse_peak`

Every system answers this question in its own way, so the function exists twice and hides the difference. On macOS and Linux `getrusage` fills in a form about our program, and `ru_maxrss` is the peak. macOS counts it in bytes and Linux in kilobytes, so we multiply by `UNIT`: 1 or 1024. On Windows `K32GetProcessMemoryInfo` has the same information. I could not try the Windows and Linux versions here.

If the system does not answer, the function returns 0. The panel then shows 0.0 MB, which is clearly wrong and hurts nobody.

### `memuse_mb`

It divides by 1024 * 1024. For 43,253,760 bytes that is 41.25 MB.

### `draw_memory` in `meter.c`

One more line in the panel. The peak can only grow, so this number never goes down while you play.

### `row`, `one` and `files` in `tools/memory.c`

`files` lists all files with one ending. For each one `one` asks two questions: how many bytes on the disk, and how many after unpacking. It adds both to the sums through the pointers `disk` and `memory`. `files` gets the unpacking function as a parameter, so pictures and sounds share the same loop.

### `picture_size` and `sound_size`

`LoadImage` needs no window. `GetPixelDataSize` multiplies width, height and bytes per pixel. `LoadSound` converts the sound for the device. `s.stream.channels * s.stream.sampleSize / 8` is the size of one sample for all channels: 2 * 32 / 8 = 8 bytes.

### `state`

It uses `sizeof`, which the compiler calculates. The map takes 77.9 KB because it has room for 4096 cells in four layers of numbers with 4 bytes: 4096 * 4 * 4 = 65,536 bytes, plus things and lines. That room is reserved even for a small level.

### `peak`, `load` and `grow`

`grow` does what the game does at the start and prints the peak after each part. The order matters: a peak says what has happened so far, not which part is responsible. From the difference of two rows we learn what the part between them added.

## Under the hood

- **Reserved is not used.** Our program declares about 3.2 MB of global arrays, for example 512 KB for the text of a map. The system gives real memory only to the pages that are touched. A page is 16 KB on this Mac. That is why the first row says 3.8 MB for everything, libraries included.
- **Peak or current?** The current amount goes up and down. The peak answers the question of a player: "Is my computer large enough?"
- **Apple chips share their memory.** Processor and graphics card use the same 32 GB. On a computer with a separate graphics card the textures live in the memory of that card, and the peak of the program can be smaller.
- **Why no memory counter around `malloc`?** Our own code asks for almost no memory while it runs. The libraries do, and a counter of ours would not see them. The system sees everything.

## Testing

`tests/memuse_test.c` opens no window. It checks:

- the unit: 2.5 * 1024 * 1024 bytes are 2.5 MB
- 600 loaded levels do not need more than 32 MB of additional memory
- 64 MB that are used raise the peak, and giving them back does not lower it
- a level in play stays below 128 KB

Why 32 MB and not 0? The checking tools of the gate keep freed memory for a while to find mistakes. The limit leaves room for them and still finds a loss of 54 KB per level.

I broke it: with a `level_load` that lost 512 KB every time, the test stopped with "301.2 MB more after 100 rounds". My first attempt to break it did not work, by the way. The compiler noticed that nobody used the lost memory and removed it completely.

## Common mistakes

- **Judging a picture by its file size.** Width times height times four is the answer.
- **Confusing 1000 and 1024.** Shops count a kilobyte as 1000 bytes, programmers often as 1024. Say which one you use.
- **Saving at the wrong place.** Measure first. Our level data is less than half a percent of the pictures.
- **Trusting a test that never failed.** Break the code once and look whether the test notices.

## Checkpoint

Before moving on, check that you can say yes to each line:

- You can calculate the memory of a picture with 256 by 256 pixels.
- You can say which three parts of the game take the most memory.
- You can explain the difference between peak and current.
- The panel shows a number for your computer.

## Exercises

1. How much memory does a picture of 256 by 256 pixels need?
2. A sound of 2 seconds, 48,000 samples per second, two channels, four bytes. How many KB?
3. Print the size of the bot, `bot_t`, in `state`. Why is it so large?
4. The weapon sheets have four pictures of 512 by 256. What would one sheet need with pictures half as wide and half as high?

## Answers

1. 256 * 256 * 4 = 262,144 bytes = 256 KB.
2. 2 * 48,000 * 2 * 4 = 768,000 bytes = 750 KB.
3. Include `bot.h` and add a row. It stores two numbers for each of 4096 cells: 2 * 4096 * 4 = 32,768 bytes, 32 KB. The game itself does not contain a running bot.
4. 4 * 256 * 128 * 4 bytes = 524,288 bytes = 512 KB, a quarter of 2048 KB.

## What you learned

- Files are compressed, memory is not.
- The peak tells you whether a computer is large enough.
- In this game the pictures fill the memory, the level does not.
- A leak shows itself through repetition, and a test can repeat.

## Next

[Lesson 0xE2 - Load Time](chapter-0xE2-load-time.md): all these bytes have to be loaded, and we measure how long the player waits.
