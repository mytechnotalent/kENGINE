# Lesson 0xFE - The Road to kDOOM

> **Before you start:** [Lesson 0xFD - Appendix: Glossary](chapter-0xFD-appendix-glossary.md)
>
> **Goal:** see how much of a real Doom engine you already know, and write a small file in the format that Doom has used since 1993. By the end you will be able to open a WAD file with a program of your own, and you will know where to go next.
>
> **Files:** [`lessons/0xFE-the-road-to-kdoom/`](../lessons/0xFE-the-road-to-kdoom/)

This chapter adds nothing to the game. Its program is called `tinywad`.

## What you need

- Lesson `0x12`: files and bytes
- Lesson `0x66`: packing assets into one file
- Lesson `0xCC`: numbers written with the lowest byte first
- Lesson `0xFB`: things, lines and sectors of our own maps

## New words

| Word | Meaning |
| --- | --- |
| WAD | the file in which Doom keeps everything: maps, pictures, sounds |
| lump | one named piece of data inside a WAD |
| IWAD and PWAD | a complete game file, and a patch file that adds or replaces lumps |
| map unit | the measure of Doom maps, a whole number; a player is 56 units high |
| BSP tree | a map cut into small pieces by a tree of straight lines |
| tic | one step of the Doom simulation, 1/35 of a second |
| fixed point | a fraction stored in a whole number |
| framebuffer | a picture in memory that is filled pixel by pixel and then shown |

## Two courses that come next

**[kDOOM Development](https://github.com/mytechnotalent/kDOOM-Development)** is a book like this one. You build kDOOM, an engine in C and raylib that plays the original Doom data. It starts with 24 preambles on the basics, which will feel familiar, and has 35 chapters that build the engine file by file. It uses GCC and raylib 5.5, so a few signatures differ from ours.

**[kDOOM Hacking](https://github.com/mytechnotalent/kDOOM-Hacking)** goes the other way. It takes the finished program and looks at it from outside, as somebody who has no source code. It is a course in reverse engineering: finding out how a program works by reading its machine code. Lessons `0x04` and `0x05` gave you the first look at that.

You do not need permission, money or a special computer for either. For kDOOM you need Doom data: the shareware file `doom1.wad` comes with it.

## What you know already

Our engine borrowed many ideas from Doom. This table shows where each one came up here and where the kDOOM book uses it.

| Idea | In kENGINE | In kDOOM Development |
| --- | --- | --- |
| many assets in one file with a directory | `0x66`, `0xB4` | Chapters 2 and 3, Appendix 2 |
| palette and light tables | `0x23`, `0x70` | Chapters 4 and 27 |
| sectors with floor and ceiling heights | `0x5B` | Chapters 7 and 8 |
| lines that do something when crossed or used | `0x6D`, `0xFB` | Chapters 20 and 24 |
| doors and lifts | `0x6A`, `0x6B` | Chapter 21 |
| walking, sliding, steps | `0x5B`, `0x80` | Chapters 13 and 17 |
| shots that hit at once, and shots that fly | `0x88`, `0x89` | Chapter 14 |
| enemies as state machines | `0x34`, `0x8D` | Chapters 12 and 15 |
| a table for every kind of thing | `0xB0`, `0xC0` | Chapter 10 |
| pictures that turn to the camera | `0x1F`, `0x59` | Chapter 30 |
| looking at columns of pixels | `0x58` | Chapters 26 to 29 |
| fixed steps, however quickly we draw | `0x0B` | Chapter 33 |

Three things are new. The next sections prepare you for them.

## New: maps without a grid

Our maps are grids of square cells. To find the sector under the player we divide and look into an array. Doom maps have no grid. Walls run in any direction, and a room can be a triangle. The data of a map comes in lumps:

| Lump | Bytes per entry | Content |
| --- | --- | --- |
| `THINGS` | 10 | player starts, monsters, items: x, y, angle, type, options |
| `LINEDEFS` | 14 | lines from one corner to another, with flags, special and tag |
| `SIDEDEFS` | 30 | the textures on one side of a line, and the sector it faces |
| `VERTEXES` | 4 | corner points: x and y |
| `SECTORS` | 26 | floor, ceiling, their textures, light, special, tag |
| `SEGS`, `SSECTORS`, `NODES` | 12, 4, 28 | the BSP tree |

The words are old friends: a linedef has a special and a tag, exactly like ours. In our map the line of a door is a line on the grid; in Doom the lines *are* the map.

**The BSP tree** answers the question "in which part of the map is this point?". BSP is short for binary space partitioning, cutting space in two. Imagine a map on paper. Draw a straight line through it: every point is on one side or on the other. Cut each half again, and again, until each piece is so simple that all its walls can be seen from every point in it. Such a piece is called a subsector.

The first map of Doom, E1M1, has 237 subsectors and 236 cuts. To find a point we do not test 237 pieces. We ask at each cut "left or right?" and follow the answer. Each question throws away a part of the map, and after a few questions we are there. In lesson `0x11` a hash table saved searching; here a tree does it. The tree also tells the engine what is near and what is far, so it can draw from front to back.

## New: whole numbers in place of fractions

The computers of 1993 were slow with fractions. Doom stores them in whole numbers. Its type `fixed_t` has 32 bits: 16 for the whole part and 16 for the fraction. In this format, 1 is stored as 65,536.

```text
 20.5  x 65536 = 1343488
  0.25 x 65536 =   16384
 -1.5  x 65536 =  -98304
```

Adding works as always. Multiplying needs care: 1.0 x 1.0 is 65,536 x 65,536, and that is much too large. So we calculate with 64 bits and divide by 65,536 once.

The largest whole part is 32,767. Beyond that the number does not fit, and for this reason Doom maps cannot be larger. kDOOM itself calculates with `float`, as we do. You meet fixed point when you read the original source or its data.

## New: 35 steps per second

We simulate 60 steps per second, Doom 35. A door that moves 2 units per tic moves 70 units per second. In our code a duration is a number of seconds, in Doom it is a number of tics: 35 is one second, 150 a little over four.

## The WAD format

A WAD has three parts:

```text
header       12 bytes   "IWAD" or "PWAD", number of lumps, place of the directory
lumps        any size   one after the other
directory    16 bytes per lump: place, size, name with up to 8 letters
```

All numbers are little-endian. Our file gets two lumps. `THINGS` holds a player start (type 1) and an imp (type 3001), with 10 bytes each. `VERTEXES` holds the four corners of a room, 256 units wide, with 4 bytes each. Where does everything go?

| Part | Starts at | Bytes |
| --- | --- | --- |
| header | 0 | 12 |
| `THINGS` | 12 | 2 x 10 = 20 |
| `VERTEXES` | 32 | 4 x 4 = 16 |
| directory | 48 | 2 x 16 = 32 |
| end | 80 | |

It is a correct WAD, but not a map that you can play. For that it would need all ten lumps of a map. Making them by hand is no fun, and there are editors for it, such as Ultimate Doom Builder.

## The code

```c
// src/fixed.h
#ifndef FIXED_H
#define FIXED_H

#include <stdint.h>

// Bits behind the binary point.
#define FRAC_BITS 16
// The number 1 in fixed point.
#define FRAC_UNIT 65536

/**
 * @brief A number with 16 bits before and 16 bits behind the point
 */
typedef int32_t fixed_t;

/**
 * @brief Turn a fraction into fixed point
 *
 * @param f value from -32768 up to, but not including, 32768
 * @return fixed-point number, cut toward zero
 */
fixed_t fixed_from(double f);

/**
 * @brief Turn fixed point into a fraction
 *
 * @param x fixed-point number
 * @return the same value
 */
double fixed_to(fixed_t x);

/**
 * @brief Multiply two fixed-point numbers
 *
 * @param a first number
 * @param b second number
 * @return product; the caller keeps it below 32768
 */
fixed_t fixed_mul(fixed_t a, fixed_t b);

#endif // FIXED_H
```

```c
// src/fixed.c
#include "fixed.h"

fixed_t fixed_from(double f) { return (fixed_t)(f * FRAC_UNIT); }

double fixed_to(fixed_t x) { return (double)x / FRAC_UNIT; }

fixed_t fixed_mul(fixed_t a, fixed_t b) {
  return (fixed_t)((int64_t)a * b / FRAC_UNIT);
}
```

```c
// src/wad.h
#ifndef WAD_H
#define WAD_H

#include <stdbool.h>
#include <stdint.h>

// Bytes in the header and in one entry of the directory.
#define WAD_HEADER 12
#define WAD_ENTRY 16
// Bytes in a lump name, without a terminator.
#define WAD_NAME 8
// Largest file this lesson builds.
#define WAD_MAX 4096

/**
 * @brief A WAD file in memory
 */
typedef struct {
  uint8_t bytes[WAD_MAX]; // The file.
  int size;               // Bytes used.
} wad_t;

/**
 * @brief One lump to write, or one that was found
 */
typedef struct {
  char name[WAD_NAME + 1]; // Name with a terminator.
  const uint8_t *data;     // First byte.
  int size;                // Bytes.
} lump_t;

/**
 * @brief Write a number, lowest byte first
 *
 * @param at destination
 * @param value number
 * @param bytes 2 or 4
 * @return none
 */
void wad_put(uint8_t *at, int32_t value, int bytes);

/**
 * @brief Read a number, lowest byte first
 *
 * @param at source
 * @param bytes 2 or 4
 * @return number with its sign
 */
int32_t wad_get(const uint8_t *at, int bytes);

/**
 * @brief Build a PWAD: header, lumps, directory
 *
 * @param w file, replaced when there is room
 * @param lumps lumps in order
 * @param count number of lumps
 * @return false when the file would not fit
 */
bool wad_build(wad_t *w, const lump_t *lumps, int count);

/**
 * @brief Number of lumps in a file
 *
 * @param w file
 * @return count, or -1 when this is not a complete WAD file
 */
int wad_count(const wad_t *w);

/**
 * @brief Look at one entry of the directory
 *
 * @param w file for which wad_count was not negative
 * @param i index from 0
 * @param out receives the lump, its data points into the file
 * @return false when the index or the entry is bad
 */
bool wad_lump(const wad_t *w, int i, lump_t *out);

/**
 * @brief Find the last lump with a name
 *
 * @param w file
 * @param name name
 * @return index, or -1
 */
int wad_find(const wad_t *w, const char *name);

#endif // WAD_H
```

```c
// src/wad.c
#include "wad.h"
#include <string.h>

void wad_put(uint8_t *at, int32_t value, int bytes) {
  for (int i = 0; i < bytes; ++i)
    at[i] = (uint8_t)((uint32_t)value >> (8 * i));
}

int32_t wad_get(const uint8_t *at, int bytes) {
  uint32_t value = 0;
  for (int i = 0; i < bytes; ++i)
    value |= (uint32_t)at[i] << (8 * i);
  return bytes == 2 ? (int16_t)value : (int32_t)value;
}

/**
 * @brief Offset behind the last lump, where the directory starts
 *
 * @param lumps lumps
 * @param count number of lumps
 * @return size of the header and the lumps
 */
static int lumps_end(const lump_t *lumps, int count) {
  int size = WAD_HEADER;
  for (int i = 0; i < count; ++i)
    size += lumps[i].size;
  return size;
}

/**
 * @brief Start a file with its header
 *
 * @param w file, replaced
 * @param count number of lumps
 * @param table offset of the directory
 * @return index of the first lump, 0
 */
static int put_header(wad_t *w, int count, int table) {
  memset(w, 0, sizeof(*w));
  memcpy(w->bytes, "PWAD", 4);
  wad_put(w->bytes + 4, count, 4);
  wad_put(w->bytes + 8, table, 4);
  w->size = table + count * WAD_ENTRY;
  return 0;
}

/**
 * @brief Write one lump and its entry in the directory
 *
 * @param w file
 * @param entry offset of the entry
 * @param at offset of the data
 * @param l lump
 * @return offset behind the data
 */
static int put_lump(wad_t *w, int entry, int at, const lump_t *l) {
  wad_put(w->bytes + entry, at, 4);
  wad_put(w->bytes + entry + 4, l->size, 4);
  memcpy(w->bytes + entry + 8, l->name, strnlen(l->name, WAD_NAME));
  memcpy(w->bytes + at, l->data, (size_t)l->size);
  return at + l->size;
}

bool wad_build(wad_t *w, const lump_t *lumps, int count) {
  int table = lumps_end(lumps, count), at = WAD_HEADER;
  if (table + count * WAD_ENTRY > WAD_MAX)
    return false;
  for (int i = put_header(w, count, table); i < count; ++i)
    at = put_lump(w, table + i * WAD_ENTRY, at, &lumps[i]);
  return at == table;
}

/**
 * @brief Whether a range of bytes lies inside the file
 *
 * @param w file
 * @param at first byte
 * @param size bytes
 * @return true when all of them exist
 */
static bool inside(const wad_t *w, int32_t at, int32_t size) {
  return at >= 0 && size >= 0 && at <= w->size && size <= w->size - at;
}

/**
 * @brief Whether the file starts with one of the two marks
 *
 * @param w file
 * @return true for IWAD and PWAD
 */
static bool marked(const wad_t *w) {
  return memcmp(w->bytes, "IWAD", 4) == 0 || memcmp(w->bytes, "PWAD", 4) == 0;
}

int wad_count(const wad_t *w) {
  if (!inside(w, 0, WAD_HEADER) || !marked(w))
    return -1;
  int32_t count = wad_get(w->bytes + 4, 4), table = wad_get(w->bytes + 8, 4);
  bool ok = count >= 0 && count <= WAD_MAX / WAD_ENTRY;
  return ok && inside(w, table, count * WAD_ENTRY) ? count : -1;
}

/**
 * @brief Offset of an entry of the directory
 *
 * @param w file with a good header
 * @param i index
 * @return offset in bytes
 */
static int entry_at(const wad_t *w, int i) {
  return wad_get(w->bytes + 8, 4) + i * WAD_ENTRY;
}

/**
 * @brief Read one entry of the directory
 *
 * @param w file
 * @param e first byte of the entry
 * @return lump, its data is NULL when it lies outside the file
 */
static lump_t read_entry(const wad_t *w, const uint8_t *e) {
  int32_t at = wad_get(e, 4), size = wad_get(e + 4, 4);
  lump_t l = {.data = inside(w, at, size) ? w->bytes + at : NULL, .size = size};
  memcpy(l.name, e + 8, WAD_NAME);
  return l;
}

bool wad_lump(const wad_t *w, int i, lump_t *out) {
  if (i < 0 || i >= wad_count(w))
    return false;
  *out = read_entry(w, w->bytes + entry_at(w, i));
  return out->data != NULL;
}

int wad_find(const wad_t *w, const char *name) {
  lump_t l;
  for (int i = wad_count(w) - 1; i >= 0; --i)
    if (wad_lump(w, i, &l) && strcmp(l.name, name) == 0)
      return i;
  return -1;
}
```

```c
// src/tiny.h
#ifndef TINY_H
#define TINY_H

#include "wad.h"
#include <stdbool.h>

/**
 * @brief Build a file with the THINGS and VERTEXES of a square room
 *
 * @param w file, replaced
 * @return true on success
 */
bool tiny_build(wad_t *w);

/**
 * @brief Write the file, read it back and print what is in it
 *
 * @param path file path
 * @return 0 on success, 1 otherwise
 */
int tiny_run(const char *path);

#endif // TINY_H
```

```c
// src/tiny.c
#include "tiny.h"
#include "fixed.h"
#include "raylib.h"
#include <stdio.h>
#include <string.h>

// Numbers in one thing and in one vertex, and bytes in each number.
#define THING_NUMBERS 5
#define VERTEX_NUMBERS 2
#define NUMBER 2

// Per thing: x, y, angle, type, options.
static const int THINGS[] = {64, 64, 90, 1, 7, 192, 192, 270, 3001, 7};
// Per vertex: x, y. The corners of a room 256 units wide.
static const int VERTEXES[] = {0, 0, 0, 256, 256, 256, 256, 0};

/**
 * @brief Write a row of 16-bit numbers
 *
 * @param out destination
 * @param numbers numbers
 * @param count how many
 * @return bytes written
 */
static int pack(uint8_t *out, const int *numbers, int count) {
  for (int i = 0; i < count; ++i)
    wad_put(out + i * NUMBER, numbers[i], NUMBER);
  return count * NUMBER;
}

bool tiny_build(wad_t *w) {
  uint8_t a[sizeof(THINGS)], b[sizeof(VERTEXES)];
  int na = pack(a, THINGS, (int)(sizeof(THINGS) / sizeof(THINGS[0])));
  int nb = pack(b, VERTEXES, (int)(sizeof(VERTEXES) / sizeof(VERTEXES[0])));
  lump_t lumps[] = {{"THINGS", a, na}, {"VERTEXES", b, nb}};
  return wad_build(w, lumps, 2);
}

/**
 * @brief Print the records of a lump, one per line
 *
 * @param l lump
 * @param numbers 16-bit numbers in one record
 * @return none
 */
static void print_records(const lump_t *l, int numbers) {
  for (int i = 0; i < l->size / NUMBER; ++i)
    printf("%s%6d%s", i % numbers == 0 ? "   " : "",
           wad_get(l->data + i * NUMBER, NUMBER),
           i % numbers == numbers - 1 ? "\n" : "");
}

/**
 * @brief Print every lump of a file
 *
 * @param w file
 * @return none
 */
static void print_wad(const wad_t *w) {
  lump_t l;
  printf("%d bytes, %d lumps\n", w->size, wad_count(w));
  for (int i = 0; wad_lump(w, i, &l); ++i) {
    printf("  %-8s %d bytes\n", l.name, l.size);
    print_records(&l, l.name[0] == 'T' ? THING_NUMBERS : VERTEX_NUMBERS);
  }
}

/**
 * @brief Read a file into memory
 *
 * @param w receives the file
 * @param path file path
 * @return false when it is missing, too large or no WAD file
 */
static bool load(wad_t *w, const char *path) {
  int size = 0;
  unsigned char *data = LoadFileData(path, &size);
  bool fits = data != NULL && size <= WAD_MAX;
  if (fits)
    memcpy(w->bytes, data, (size_t)size), w->size = size;
  return UnloadFileData(data), fits && wad_count(w) >= 0;
}

/**
 * @brief Write the tiny file and read it back
 *
 * @param in receives what was read
 * @param path file path
 * @return true on success
 */
static bool round_trip(wad_t *in, const char *path) {
  static wad_t out;
  return tiny_build(&out) && SaveFileData(path, out.bytes, out.size) &&
         load(in, path);
}

int tiny_run(const char *path) {
  static wad_t in;
  SetTraceLogLevel(LOG_NONE);
  if (!round_trip(&in, path))
    return printf("could not write and read %s\n", path), 1;
  printf("%s: ", path), print_wad(&in);
  return printf("20.5 in fixed point: %d\n", fixed_from(20.5)), 0;
}
```

```c
// src/main.c
#include "tiny.h"

int main(int argc, char **argv) {
  return tiny_run(argc > 1 ? argv[1] : "tiny.wad");
}
```

## Build and run

```sh
cd lessons/0xFE-the-road-to-kdoom
make run
```

```text
build/tiny.wad: 80 bytes, 2 lumps
  THINGS   20 bytes
       64    64    90     1     7
      192   192   270  3001     7
  VERTEXES 16 bytes
        0     0
        0   256
      256   256
      256     0
20.5 in fixed point: 1343488
```

The columns of `THINGS` are x, y, angle, type and options. 90 degrees looks north, 270 south. Options 7 means "in every difficulty": 1 + 2 + 4.

Look at the bytes with `xxd -g 2 build/tiny.wad`:

```text
00000000: 5057 4144 0200 0000 3000 0000 4000 4000  PWAD....0...@.@.
00000010: 5a00 0100 0700 c000 c000 0e01 b90b 0700  Z...............
00000020: 0000 0000 0000 0001 0001 0001 0001 0000  ................
00000030: 0c00 0000 1400 0000 5448 494e 4753 0000  ........THINGS..
00000040: 2000 0000 1000 0000 5645 5254 4558 4553   .......VERTEXES
```

`0200 0000` is the 2 for two lumps. `3000 0000` is `0x30`, which is 48, the place of the directory. `b90b` is the imp: `0x0BB9` is 3001.

## Line by line

### fixed.c

- `fixed_from` multiplies by 65,536, `fixed_to` divides by it.
- `fixed_mul` multiplies with 64 bits first. 20.5 x 2 becomes 1,343,488 x 131,072 / 65,536 = 2,686,976, which is 41.0.

### wad.c

- `wad_put` writes the lowest byte first. 3001 is `0x0BB9`, so `B9` and then `0B`.
- `wad_get` puts the bytes together again. Two bytes can mean a negative number: `C0 FF` is `0xFFC0`, and `(int16_t)` makes -64 of it. Without this step it would be 65,472.
- `lumps_end` adds up the header and all lumps: 12 + 20 + 16 = 48. There the directory begins.
- `put_header` clears the memory and writes the 12 bytes. It returns 0, the index of the first lump, so that the loop in `wad_build` can start with it.
- `put_lump` writes the data and its entry in the directory, and returns the place for the next lump. `strnlen` stops after 8 letters. "VERTEXES" has exactly 8, so in the file no zero byte follows it.
- `wad_build` refuses what does not fit and then writes everything.
- `inside` asks whether some bytes are really in the file. It writes `size <= w->size - at` and not `at + size <= w->size`, because the sum of two huge numbers could be too large for an `int`.
- `marked` looks for IWAD or PWAD. `wad_count` checks the header and the directory and returns the number of lumps, or -1.
- `entry_at` calculates the place of an entry: 48 + 1 x 16 = 64 for the second one. `read_entry` reads it, `wad_lump` gives it to you.
- `wad_find` searches from the end. When two lumps have the same name, the later one wins. This is how a PWAD replaces a picture of the game without changing the game's own file.

### tiny.c

- `pack` writes a list of numbers with 2 bytes each. `tiny_build` makes the two lumps with it.
- `print_records` prints 5 numbers per line for things and 2 for corners. `print_wad` prints every lump.
- `load` reads a file and checks it. `round_trip` writes and reads. `tiny_run` does it all and prints the fixed-point example.

## Under the hood

### Why the directory is at the end

A program that packs a WAD does not know in advance how large the lumps will be. With the directory at the end it can write lump after lump and note the places. At last it writes the directory, goes back to the start and fills in one number in the header.

### Names tell what belongs together

A real map begins with an empty lump named `E1M1`. It has size 0 and works as a sign: the next ten lumps belong to this map. `doom1.wad` holds 1,264 lumps in 4,196,020 bytes, and `THINGS` appears once for every map. So "the last one wins" is right for pictures, but for a map you find the sign first and then count on from there.

## Testing

`make test` ends with:

```text
wad: numbers, layout, find, damage, fixed: ok
```

- **numbers:** 3001, -64 and -2 survive writing and reading, and the lowest byte comes first.
- **layout:** every place from the table above, down to the single byte.
- **find:** of two lumps with one name, the last is found.
- **damage:** a file that is one byte short, a wrong mark, -1 lumps, a lump that points behind the end. All are refused.
- **fixed:** the numbers of this chapter.

Broken on purpose, each version was caught: numbers without a sign, the first lump wins, no check of the end, and the highest byte first.

We also read the file with a second program, a few lines of Python. It found the same places, sizes and names:

```text
b'PWAD' 2 48
(12, 20, b'THINGS\x00\x00')
(32, 16, b'VERTEXES')
```

## Common mistakes

- **Writing a struct with one call.** The compiler may put gaps between the fields. Write each number on its own.
- **Treating a lump name as a C text.** With 8 letters there is no zero byte at the end. Copy it into 9 bytes first.
- **Trusting the numbers in a file.** Somebody else made it. Check each place and size before you follow it.
- **Comparing speeds without the clock.** 2 per tic and 2 per step are different: 70 and 120 per second.

## Checkpoint

You are done when

- `make run` prints two lumps,
- you find the number of lumps in the output of `xxd`,
- you can explain what a BSP tree is good for, in two sentences.

## Exercises

1. How large is a WAD with one lump of 100 bytes, and where does its directory start?
2. Which number is 3.75 in fixed point?
3. An entry in the directory has the bytes `0C 00 00 00 14 00 00 00` before its name. What do they say?
4. Add a third lump `SECTORS` with one sector: 26 bytes with floor 0, ceiling 128, two names of 8 letters, light 160, special 0, tag 0.

## Answers

1. 12 + 100 + 16 = 128 bytes. The directory starts at 112.
2. 3.75 x 65,536 = 245,760.
3. The lump starts at 12 and has 20 bytes. It is our `THINGS`.
4. Write floor and ceiling with `wad_put`, copy the names with `memcpy`, then write the three numbers. The directory moves to 48 + 26 = 74, and the file has 122 bytes.

## What you learned

- You know most of the ideas in a Doom engine already.
- Doom maps are lines and not cells, and a BSP tree finds the place of a point.
- Fixed point is a fraction times 65,536.
- A WAD is a header, a row of lumps and a directory.

## Next

One lesson is left. It looks back at everything you built: [0xFF - The Last Lesson](chapter-0xFF-the-last-lesson.md).
