/**
 * @file map_test.c
 * @brief Tests for the Tiled map loader
 * @author Kevin Thomas
 * @date 2026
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

#include "map.h"
#include "textfile.h"
#include <assert.h>
#include <stdio.h>

// Room for the text of the largest test map.
#define BIG_TEXT 65536
// A map with one layer: width, height and tile array go in as text.
#define SIZED_MAP                                                              \
  "{\"width\": %s, \"height\": %s, \"layers\": [{\"name\": \"sectors\", "      \
  "\"data\": %s}]}"

// A 2x2 map with a decoy layer first and a flipped GID (0x80000002) last.
static const char *SAMPLE =
    "{\"width\": 2, \"height\": 2, \"layers\": ["
    "{\"name\": \"walls\", \"data\": [9, 9, 9, 9]},"
    "{\"name\": \"sectors\", \"data\": [1, 2, 2147483650, 0]}]}";

/**
 * @brief A valid map reads its size and tiles
 *
 * @param none
 * @return none
 */
static void test_load(void) {
  map_t m;
  assert(map_load_text(&m, SAMPLE));
  assert(m.width == 2 && m.height == 2);
  assert(m.count == 4);
}

/**
 * @brief Tiles are row-major and flip flags are masked off
 *
 * @param none
 * @return none
 */
static void test_tiles(void) {
  map_t m;
  map_load_text(&m, SAMPLE);
  assert(map_tile(&m, 0, 0) == 1);
  assert(map_tile(&m, 1, 0) == 2);
  assert(map_tile(&m, 0, 1) == 2);
  assert(map_tile(&m, -1, 0) == 0 && map_tile(&m, 2, 2) == 0);
}

/**
 * @brief Oversized, layerless and non-JSON maps are rejected
 *
 * @param none
 * @return none
 */
static void test_bad(void) {
  map_t m;
  assert(!map_load_text(&m, "{\"width\": 200, \"height\": 200}"));
  assert(!map_load_text(&m, "{\"width\": 2, \"height\": 2, \"layers\": []}"));
  assert(!map_load_text(&m, "not json"));
}

/**
 * @brief A layer with fewer tiles than width times height is rejected
 *
 * @param none
 * @return none
 */
static void test_short(void) {
  map_t m;
  const char *j = "{\"width\": 2, \"height\": 2, \"layers\": "
                  "[{\"name\": \"sectors\", \"data\": [1, 2]}]}";
  assert(!map_load_text(&m, j));
}

/**
 * @brief A layer with more tiles than width times height is rejected
 *
 * @param none
 * @return none
 */
static void test_extra(void) {
  static map_t m;
  assert(!map_load_text(&m, "{\"width\": 1, \"height\": 1, \"layers\": "
                            "[{\"name\": \"sectors\", \"data\": [1, 2]}]}"));
}

/**
 * @brief Load a map with a sectors layer built from three pieces of text
 *
 * @param m map
 * @param w width as text
 * @param h height as text
 * @param data tile array as text
 * @return true when the map loaded
 */
static bool load_size(map_t *m, const char *w, const char *h,
                      const char *data) {
  char text[256];
  snprintf(text, sizeof(text), SIZED_MAP, w, h, data);
  return map_load_text(m, text);
}

/**
 * @brief Sides that are huge, negative, fractional or not numbers are rejected
 *
 * @param none
 * @return none
 */
static void test_sides(void) {
  static const char *const bad[][3] = {
      {"65536", "65536", "[]"},   {"-1", "-1", "[1]"},   {"1.5", "1", "[1]"},
      {"4294967297", "1", "[1]"}, {"1", "1e300", "[1]"}, {"\"1\"", "1", "[1]"}};
  static map_t m;
  for (int i = 0; i < 6; ++i)
    assert(!load_size(&m, bad[i][0], bad[i][1], bad[i][2]));
}

/**
 * @brief Numbers that cannot be a GID become empty tiles
 *
 * @param none
 * @return none
 */
static void test_bad_gids(void) {
  static map_t m;
  assert(map_load_text(&m,
                       "{\"width\": 3, \"height\": 1, \"layers\": [{"
                       "\"name\": \"sectors\", \"data\": [-5, 1e300, 7]}]}"));
  assert(map_tile(&m, 0, 0) == 0 && map_tile(&m, 1, 0) == 0);
  assert(map_tile(&m, 2, 0) == 7);
}

/**
 * @brief A failed load leaves the old map intact
 *
 * @param none
 * @return none
 */
static void test_keep(void) {
  static map_t m;
  assert(map_load_text(&m, SAMPLE));
  assert(!load_size(&m, "3", "1", "[7, 7]") && m.width == 2);
  assert(!load_size(&m, "3", "1", "[7, 7, 7") && m.width == 2);
  assert(!map_load_file(&m, "build/no_such_map.json"));
  assert(m.count == 4 && map_tile(&m, 0, 0) == 1);
}

/**
 * @brief Write a full 64x64 map the way Tiled does, one number per line
 *
 * @param text destination of BIG_TEXT bytes
 * @return none
 */
static void big_map(char *text) {
  int n = snprintf(text, BIG_TEXT,
                   "{\"width\": 64, \"height\": 64, "
                   "\"layers\": [{\"name\": \"sectors\", \"data\": [0");
  for (int i = 1; i < MAP_MAX; ++i)
    n += snprintf(text + n, (size_t)(BIG_TEXT - n), ",\n     %d", i % 100);
  snprintf(text + n, (size_t)(BIG_TEXT - n), "]}]}");
}

/**
 * @brief The largest allowed map loads from a file
 *
 * @param none
 * @return none
 */
static void test_big_file(void) {
  static char text[BIG_TEXT];
  static map_t m;
  big_map(text);
  assert(file_write("build/big.json", text));
  assert(map_load_file(&m, "build/big.json"));
  assert(m.count == MAP_MAX && map_tile(&m, 63, 63) == 4095 % 100);
}

int main(void) {
  test_load(), test_tiles();
  test_bad(), test_short(), test_extra(), test_sides();
  test_bad_gids(), test_keep(), test_big_file();
  return 0;
}
