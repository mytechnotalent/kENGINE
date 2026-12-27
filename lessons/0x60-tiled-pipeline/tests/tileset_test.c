/**
 * @file tileset_test.c
 * @brief Tests for tileset slicing and GID flags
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

// A 4-column tileset of 32x32 tiles with a 2px margin and 1px spacing.
static const tileset_t TS = {4, 32, 32, 2, 1};

/**
 * @brief Flags are stripped and empty is zero
 *
 * @param none
 * @return none
 */
static void test_id(void) {
  assert(tile_id(0) == 0);
  assert(tile_id(5) == 5);
  assert(tile_id(5 | TILE_FLIP_H | TILE_FLIP_V) == 5);
}

/**
 * @brief Rectangles follow margin, spacing and the row wrap
 *
 * @param none
 * @return none
 */
static void test_rect(void) {
  Rectangle r = tile_rect(&TS, 1);
  assert(r.x == 2 && r.y == 2 && r.width == 32);
  r = tile_rect(&TS, 5);
  assert(r.x == 2 && r.y == 35);
  r = tile_rect(&TS, 6);
  assert(r.x == 35 && r.y == 35);
}

/**
 * @brief An empty tile has an empty rectangle
 *
 * @param none
 * @return none
 */
static void test_empty(void) {
  Rectangle r = tile_rect(&TS, 0);
  assert(r.width == 0 && r.height == 0);
}

/**
 * @brief Flips negate the size and leave the corner alone
 *
 * @param none
 * @return none
 */
static void test_flips(void) {
  Rectangle plain = tile_rect(&TS, 2);
  Rectangle h = tile_rect_gid(&TS, 2 | TILE_FLIP_H);
  assert(h.x == plain.x && h.width == -plain.width);
  assert(h.y == plain.y && h.height == plain.height);
  Rectangle v = tile_rect_gid(&TS, 2 | TILE_FLIP_V);
  assert(v.y == plain.y && v.height == -plain.height);
}

/**
 * @brief A second tileset counts its tiles from its own firstgid
 *
 * @param none
 * @return none
 */
static void test_local(void) {
  assert(tile_local(1, 1) == 1 && tile_local(16, 1) == 16);
  assert(tile_local(101 | TILE_FLIP_H, 101) == 1);
  assert(tile_local(105, 101) == 5);
  assert(tile_local(100, 101) == 0 && tile_local(0, 1) == 0);
}

/**
 * @brief Flag predicates read their bits
 *
 * @param none
 * @return none
 */
static void test_flags(void) {
  assert(tile_flip_h(TILE_FLIP_H) && !tile_flip_h(TILE_FLIP_V));
  assert(tile_flip_v(TILE_FLIP_V) && !tile_flip_v(TILE_FLIP_H));
  assert(tile_flip_d(TILE_FLIP_D) && !tile_flip_d(0));
}

int main(void) {
  test_id(), test_rect();
  test_empty(), test_flips(), test_flags();
  test_local();
  return 0;
}
