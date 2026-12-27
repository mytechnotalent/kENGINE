/**
 * @file grid_test.c
 * @brief Tests for the solid-cell grid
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

#include "grid.h"
#include <assert.h>
#include <math.h>

// Small test map: 5x5 with a wall at (2,2).
static const char *const ROWS[] = {
    "#####", "#...#", "#.#.#", "#...#", "#####",
};
// Grid over the test map.
static const grid_t GRID = {5, 5, ROWS};

/**
 * @brief Walls are solid and outside the map is solid
 *
 * @param none
 * @return none
 */
static void test_solid(void) {
  assert(grid_solid(&GRID, 0, 0));
  assert(!grid_solid(&GRID, 1, 1));
  assert(grid_solid(&GRID, 2, 2));
  assert(grid_solid(&GRID, -1, 2) && grid_solid(&GRID, 5, 2));
}

/**
 * @brief A square is blocked only when it overlaps a wall
 *
 * @param none
 * @return none
 */
static void test_blocked(void) {
  assert(!grid_blocked(&GRID, 1.5f, 1.5f, 0.3f));
  assert(grid_blocked(&GRID, 1.5f, 2.5f, 0.6f));
}

/**
 * @brief A square wider than a cell cannot swallow a pillar
 *
 * @param none
 * @return none
 */
static void test_wide(void) { assert(grid_blocked(&GRID, 2.5f, 2.5f, 1.2f)); }

/**
 * @brief Free movement changes both coordinates
 *
 * @param none
 * @return none
 */
static void test_move_free(void) {
  Vector2 p =
      grid_move(&GRID, (Vector2){1.5f, 1.5f}, (Vector2){0.1f, 0.1f}, 0.3f);
  assert(fabsf(p.x - 1.6f) < 0.001f && fabsf(p.y - 1.6f) < 0.001f);
}

/**
 * @brief A blocked axis stays put while the other slides
 *
 * @param none
 * @return none
 */
static void test_slide(void) {
  Vector2 p =
      grid_move(&GRID, (Vector2){1.5f, 2.5f}, (Vector2){1.0f, 0.2f}, 0.3f);
  assert(fabsf(p.x - 1.5f) < 0.001f);
  assert(fabsf(p.y - 2.7f) < 0.001f);
}

/**
 * @brief Moving out of the map is blocked
 *
 * @param none
 * @return none
 */
static void test_outside(void) {
  Vector2 p =
      grid_move(&GRID, (Vector2){1.5f, 1.5f}, (Vector2){-5.0f, 0.0f}, 0.3f);
  assert(fabsf(p.x - 1.5f) < 0.001f);
}

int main(void) {
  test_solid(), test_blocked(), test_wide();
  test_move_free(), test_slide(), test_outside();
  return 0;
}
