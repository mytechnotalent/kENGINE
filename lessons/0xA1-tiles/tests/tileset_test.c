/**
 * @file tileset_test.c
 * @brief Tests for slicing the 128x128 tileset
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
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER
 * DEALINGS IN THE SOFTWARE.
 */

#include "tileset.h"
#include <assert.h>

// assets/tiles.png: 4 columns of 128x128 tiles, margin 2, spacing 1.
static const tileset_t TS = {4, 128, 128, 2, 1};

/**
 * @brief Whether a rectangle has these values
 *
 * @param r rectangle
 * @param x left
 * @param y top
 * @param w width
 * @param h height
 * @return true when equal
 */
static bool is(Rectangle r, float x, float y, float w, float h) {
  return r.x == x && r.y == y && r.width == w && r.height == h;
}

/**
 * @brief The id is what remains without the flip bits
 *
 * @param none
 * @return none
 */
static void test_id(void) {
  assert(tile_id(0) == 0 && tile_id(5) == 5);
  assert(tile_id(5 | TILE_FLIP_H | TILE_FLIP_V) == 5);
}

/**
 * @brief Rectangles step by tile plus spacing, starting after the margin
 *
 * @param none
 * @return none
 */
static void test_rect(void) {
  assert(is(tile_rect(&TS, 1), 2, 2, 128, 128));
  assert(is(tile_rect(&TS, 4), 389, 2, 128, 128));
  assert(is(tile_rect(&TS, 6), 131, 131, 128, 128));
  assert(is(tile_rect(&TS, 0), 0, 0, 0, 0));
}

/**
 * @brief A flip keeps the corner and makes one size negative
 *
 * @param none
 * @return none
 */
static void test_flips(void) {
  assert(is(tile_rect_gid(&TS, 6 | TILE_FLIP_H), 131, 131, -128, 128));
  assert(is(tile_rect_gid(&TS, 6 | TILE_FLIP_V), 131, 131, 128, -128));
}

/**
 * @brief Each flag has its own bit
 *
 * @param none
 * @return none
 */
static void test_flags(void) {
  assert(tile_flip_h(TILE_FLIP_H) && !tile_flip_h(TILE_FLIP_V));
  assert(tile_flip_v(TILE_FLIP_V) && !tile_flip_v(TILE_FLIP_H));
  assert(tile_flip_d(TILE_FLIP_D) && !tile_flip_d(0));
}

/**
 * @brief The last tile plus the margin ends exactly at the image edge
 *
 * @param none
 * @return none
 */
static void test_image(void) {
  Image img = LoadImage("assets/tiles.png");
  Rectangle last = tile_rect(&TS, 8);
  assert(img.data);
  assert(img.width == (int)(last.x + last.width) + TS.margin);
  assert(img.height == (int)(last.y + last.height) + TS.margin);
  UnloadImage(img);
}

/**
 * @brief Count see-through pixels of a tile
 *
 * @param img image
 * @param id tile
 * @return count
 */
static int holes(Image img, int id) {
  Rectangle r = tile_rect(&TS, id);
  int n = 0;
  for (int y = (int)r.y; y < (int)(r.y + r.height); ++y)
    for (int x = (int)r.x; x < (int)(r.x + r.width); ++x)
      n += GetImageColor(img, x, y).a == 0;
  return n;
}

/**
 * @brief No rectangle touches the transparent margin or spacing
 *
 * @param none
 * @return none
 */
static void test_no_gap(void) {
  Image img = LoadImage("assets/tiles.png");
  for (int id = 1; id <= 8; ++id)
    assert(holes(img, id) == 0);
  assert(GetImageColor(img, 130, 50).a == 0);
  UnloadImage(img);
}

int main(void) {
  SetTraceLogLevel(LOG_WARNING);
  test_id(), test_rect(), test_flips(), test_flags();
  test_image(), test_no_gap();
  return 0;
}
