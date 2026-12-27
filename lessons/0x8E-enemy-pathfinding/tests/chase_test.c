/**
 * @file chase_test.c
 * @brief Tests for following a distance field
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

#include "chase.h"
#include "maze.h"
#include <assert.h>
#include <math.h>
#include <stddef.h>

// A ring of floor around one walled-in cell.
static const char *const RING_ROWS[] = {".....", ".###.", ".#.#.", ".###.",
                                        "....."};
static const grid_t RING = {5, 5, RING_ROWS};

/**
 * @brief Whether two cells are the same
 *
 * @param a first
 * @param b second
 * @return true when equal
 */
static bool same(cell_t a, cell_t b) { return a.x == b.x && a.y == b.y; }

/**
 * @brief Distances count steps around the wall
 *
 * @param none
 * @return none
 */
static void test_dist(void) {
  field_t f;
  path_field(&f, &RING, (cell_t){0, 0});
  assert(chase_dist(&f, (cell_t){0, 0}) == 0);
  assert(chase_dist(&f, (cell_t){1, 0}) == 1);
  assert(chase_dist(&f, (cell_t){4, 4}) == 8);
}

/**
 * @brief Walls, sealed cells and the outside read -1
 *
 * @param none
 * @return none
 */
static void test_unreachable(void) {
  field_t f;
  path_field(&f, &RING, (cell_t){0, 0});
  assert(chase_dist(&f, (cell_t){1, 1}) == -1);
  assert(chase_dist(&f, (cell_t){2, 2}) == -1);
  assert(chase_dist(&f, (cell_t){5, 0}) == -1);
  assert(chase_dist(&f, (cell_t){0, -1}) == -1);
}

/**
 * @brief The next cell is one step closer, the left one first
 *
 * @param none
 * @return none
 */
static void test_next(void) {
  field_t f;
  path_field(&f, &RING, (cell_t){0, 0});
  assert(same(chase_next(&f, (cell_t){2, 0}), (cell_t){1, 0}));
  assert(same(chase_next(&f, (cell_t){0, 3}), (cell_t){0, 2}));
  assert(same(chase_next(&f, (cell_t){4, 4}), (cell_t){3, 4}));
}

/**
 * @brief The target, a wall and a sealed cell stay put
 *
 * @param none
 * @return none
 */
static void test_stay(void) {
  field_t f;
  path_field(&f, &RING, (cell_t){0, 0});
  assert(same(chase_next(&f, (cell_t){0, 0}), (cell_t){0, 0}));
  assert(same(chase_next(&f, (cell_t){1, 1}), (cell_t){1, 1}));
  assert(same(chase_next(&f, (cell_t){2, 2}), (cell_t){2, 2}));
}

/**
 * @brief A walker moves once per period
 *
 * @param none
 * @return none
 */
static void test_walker_wait(void) {
  walker_t w = {{0, 0}, 0.0f};
  assert(walker_step(&w, (cell_t){1, 0}, 0.3f));
  walker_tick(&w, 0.2f);
  assert(!walker_step(&w, (cell_t){2, 0}, 0.3f) && w.at.x == 1);
  walker_tick(&w, 0.2f);
  assert(walker_step(&w, (cell_t){2, 0}, 0.3f) && w.at.x == 2);
}

/**
 * @brief Stepping to the own cell costs no time
 *
 * @param none
 * @return none
 */
static void test_walker_same(void) {
  walker_t w = {{3, 3}, 0.0f};
  assert(!walker_step(&w, (cell_t){3, 3}, 0.3f));
  assert(w.wait == 0.0f);
}

/**
 * @brief The player and the enemy both start on floor
 *
 * @param none
 * @return none
 */
static void test_starts_open(void) {
  assert(maze_open(MAZE_PLAYER) && maze_open(MAZE_ENEMY));
  assert(!maze_open((cell_t){0, 0}) && !maze_open((cell_t){10, 1}));
}

/**
 * @brief Walk the field from a cell, checking every step is floor
 *
 * @param f field
 * @param c start cell
 * @return steps until the target
 */
static int walk(const field_t *f, cell_t c) {
  int steps = 0;
  for (; chase_dist(f, c) > 0; ++steps) {
    c = chase_next(f, c);
    assert(maze_open(c));
  }
  return steps;
}

/**
 * @brief In the demo maze the enemy reaches the player by a shortest way
 *
 * @param none
 * @return none
 */
static void test_demo(void) {
  field_t f;
  path_field(&f, &MAZE, MAZE_PLAYER);
  assert(chase_dist(&f, MAZE_ENEMY) == 13);
  assert(walk(&f, MAZE_ENEMY) == 13);
}

int main(void) {
  test_dist(), test_unreachable();
  test_next(), test_stay();
  test_walker_wait(), test_walker_same();
  test_starts_open(), test_demo();
  return 0;
}
