/**
 * @file tiny.c
 * @brief Writes a tiny WAD file and reads it back
 * @author Kevin Thomas
 * @date December 26, 2026
 *
 *
 * MIT License
 *
 * Copyright (c) 2026 Kevin Thomas
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to
 * deal in the Software without restriction, including without limitation the
 * rights to use, copy, modify, merge, publish, distribute, sublicense, and/or
 * sell copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS
 * IN THE SOFTWARE.
 */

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
