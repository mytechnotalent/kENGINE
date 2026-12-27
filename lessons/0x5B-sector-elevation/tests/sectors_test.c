/**
 * @file sectors_test.c
 * @brief Tests for the sector height model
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
 * FROM, CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS
 * IN THE SOFTWARE.
 */

#include "sectors.h"
#include <assert.h>

// 4x3 map: a room, a raised platform and a low ceiling.
static const int CELLS[] = {0, 0, 0, 0, 0, 1, 2, 0, 0, 1, 3, 0};
// Sector heights.
static const sector_t DEFS[] = {{0, 0}, {0, 3}, {1, 3}, {0, 2}};
// The map.
static const sectormap_t MAP = {4, 3, CELLS, DEFS, 4};

/**
 * @brief Out-of-range cells read as solid
 *
 * @param none
 * @return none
 */
static void test_ids(void) {
  assert(sector_id(&MAP, 1, 1) == 1);
  assert(sector_id(&MAP, 2, 1) == 2);
  assert(sector_id(&MAP, -1, 1) == 0 && sector_id(&MAP, 9, 9) == 0);
}

/**
 * @brief Invalid sector ids give zero heights
 *
 * @param none
 * @return none
 */
static void test_get(void) {
  assert(sector_get(&MAP, 2).floor == 1.0f);
  assert(sector_get(&MAP, 0).floor == 0.0f);
  assert(sector_get(&MAP, 99).ceil == 0.0f);
}

/**
 * @brief Equal neighbors produce no spans
 *
 * @param none
 * @return none
 */
static void test_equal(void) {
  assert(sector_lower(&MAP, 1, 1, 0, 1).kind == SPAN_NONE);
  assert(sector_upper(&MAP, 1, 1, 0, 1).kind == SPAN_NONE);
}

/**
 * @brief A floor step produces a lower span
 *
 * @param none
 * @return none
 */
static void test_floor(void) {
  span_t sp = sector_lower(&MAP, 1, 1, 1, 0);
  assert(sp.kind == SPAN_FLOOR && sp.bottom == 0.0f && sp.top == 1.0f);
  span_t down = sector_lower(&MAP, 2, 1, -1, 0);
  assert(down.kind == SPAN_FLOOR && down.bottom == 0.0f && down.top == 1.0f);
}

/**
 * @brief A ceiling step produces an upper span
 *
 * @param none
 * @return none
 */
static void test_ceil(void) {
  span_t sp = sector_upper(&MAP, 2, 1, 0, 1);
  assert(sp.kind == SPAN_CEIL && sp.bottom == 2.0f && sp.top == 3.0f);
}

/**
 * @brief A solid neighbor produces one full wall and no upper span
 *
 * @param none
 * @return none
 */
static void test_solid(void) {
  span_t sp = sector_lower(&MAP, 1, 1, -1, 0);
  assert(sp.kind == SPAN_WALL && sp.bottom == 0.0f && sp.top == 3.0f);
  assert(sector_upper(&MAP, 1, 1, -1, 0).kind == SPAN_NONE);
}

/**
 * @brief Steps can be climbed, tall ledges and low gaps stop the player
 *
 * @param none
 * @return none
 */
static void test_enter(void) {
  assert(sector_can_enter(&MAP, 1, 2, 1.1f, 1.2f));
  assert(!sector_can_enter(&MAP, 1, 2, 0.9f, 1.2f));
  assert(sector_can_enter(&MAP, 2, 1, 0.9f, 1.2f));
  assert(!sector_can_enter(&MAP, 1, 0, 1.1f, 1.2f));
  assert(!sector_can_enter(&MAP, 2, 3, 1.1f, 1.2f));
}

/**
 * @brief The eyes follow the floor and stay below the ceiling
 *
 * @param none
 * @return none
 */
static void test_eye(void) {
  assert(sector_eye((sector_t){0, 3}, 1.5f, 0.25f) == 1.5f);
  assert(sector_eye((sector_t){1, 3}, 1.5f, 0.25f) == 2.5f);
  assert(sector_eye((sector_t){0, 1.5f}, 1.5f, 0.25f) == 1.25f);
}

/**
 * @brief Sliding checks column and row in the right order
 *
 * @param none
 * @return none
 */
static void test_slide(void) {
  Vector2 right = {1.0f, 0.0f}, up = {0.0f, -1.0f};
  Vector2 a = sector_slide(&MAP, (Vector2){1.5f, 1.5f}, right, 1.1f, 1.2f);
  assert(a.x == 2.5f && a.y == 1.5f);
  Vector2 b = sector_slide(&MAP, (Vector2){1.5f, 2.5f}, up, 1.1f, 1.2f);
  assert(b.x == 1.5f && b.y == 1.5f);
  assert(sector_slide(&MAP, b, up, 1.1f, 1.2f).y == 1.5f);
}

/**
 * @brief The first coordinate is the column, the second the row
 *
 * @param none
 * @return none
 */
static void test_at(void) {
  assert(sector_at(&MAP, (Vector2){2.5f, 1.5f}) == 2);
  assert(sector_at(&MAP, (Vector2){1.5f, 2.5f}) == 1);
}

int main(void) {
  test_slide(), test_at();
  test_enter(), test_eye();
  test_ids(), test_get();
  test_equal(), test_floor();
  test_ceil(), test_solid();
  return 0;
}
