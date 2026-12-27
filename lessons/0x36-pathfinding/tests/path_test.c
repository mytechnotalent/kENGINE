/**
 * @file path_test.c
 * @brief Tests for the grid path finder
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

#include "path.h"
#include <assert.h>
#include <stdlib.h>

// 5x5 test map with a wall column at x = 2.
static const char *const ROWS[] = {
    "#####", "#...#", "#.#.#", "#...#", "#####",
};
// Grid over the test map.
static const grid_t GRID = {5, 5, ROWS};
// Path scratch space.
static cell_t path[32];
// An open grid with no walls.
static const char *const OPEN[] = {"....", "....", "....", "...."};

/**
 * @brief Steps between two cells, ignoring walls
 *
 * @param a first cell
 * @param b second cell
 * @return columns apart plus rows apart
 */
static int steps(cell_t a, cell_t b) { return abs(a.x - b.x) + abs(a.y - b.y); }

/**
 * @brief Turn a cell number into a column and a row
 *
 * @param g grid
 * @param i cell number, counting row by row
 * @return cell
 */
static cell_t cell_of(const grid_t *g, int i) {
  return (cell_t){i % g->width, i / g->width};
}

/**
 * @brief Whether a cell inside the grid is not a wall
 *
 * @param g grid
 * @param c cell
 * @return true when open
 */
static bool open_at(const grid_t *g, cell_t c) {
  return g->rows[c.y][c.x] != '#';
}

/**
 * @brief Distances are steps over walkable cells
 *
 * @param none
 * @return none
 */
static void test_distances(void) {
  field_t f;
  path_field(&f, &GRID, (cell_t){1, 1});
  assert(f.dist[1 * 5 + 1] == 0);
  assert(f.dist[1 * 5 + 3] == 2);
  assert(f.dist[2 * 5 + 2] == -1);
}

/**
 * @brief A route starts at the player and ends at the goal
 *
 * @param none
 * @return none
 */
static void test_route(void) {
  field_t f;
  path_field(&f, &GRID, (cell_t){1, 1});
  int n = path_route(&f, (cell_t){3, 3}, path, 32);
  assert(n == 5);
  assert(path[0].x == 1 && path[0].y == 1);
  assert(path[n - 1].x == 3 && path[n - 1].y == 3);
}

/**
 * @brief Every step of the route is between adjacent cells
 *
 * @param none
 * @return none
 */
static void test_route_adjacent(void) {
  field_t f;
  path_field(&f, &GRID, (cell_t){1, 1});
  int n = path_route(&f, (cell_t){3, 3}, path, 32);
  for (int i = 1; i < n; ++i)
    assert(abs(path[i].x - path[i - 1].x) + abs(path[i].y - path[i - 1].y) ==
           1);
}

/**
 * @brief Unreachable and solid goals give no route
 *
 * @param none
 * @return none
 */
static void test_unreachable(void) {
  field_t f;
  path_field(&f, &GRID, (cell_t){1, 1});
  assert(path_route(&f, (cell_t){2, 2}, path, 32) == 0);
  assert(path_route(&f, (cell_t){-1, 1}, path, 32) == 0);
}

/**
 * @brief A goal in the start cell is a one-cell route
 *
 * @param none
 * @return none
 */
static void test_same(void) {
  field_t f;
  path_field(&f, &GRID, (cell_t){1, 1});
  int n = path_route(&f, (cell_t){1, 1}, path, 32);
  assert(n == 1 && path[0].x == 1 && path[0].y == 1);
}

/**
 * @brief A small capacity refuses rather than overflowing
 *
 * @param none
 * @return none
 */
static void test_small(void) {
  field_t f;
  path_field(&f, &GRID, (cell_t){1, 1});
  assert(path_route(&f, (cell_t){3, 3}, path, 3) == 0);
}

/**
 * @brief A start inside a wall floods nothing
 *
 * @param none
 * @return none
 */
static void test_solid_start(void) {
  field_t f;
  path_field(&f, &GRID, (cell_t){0, 0});
  assert(path_route(&f, (cell_t){1, 1}, path, 32) == 0);
}

/**
 * @brief Check one route: both ends right, every step one cell and open
 *
 * @param g grid the field was flooded on
 * @param f field
 * @param a start cell
 * @param b goal cell
 * @return none
 */
static void check_route(const grid_t *g, const field_t *f, cell_t a, cell_t b) {
  int n = path_route(f, b, path, 32);
  assert(n == f->dist[b.y * f->width + b.x] + 1);
  assert(path[0].x == a.x && path[0].y == a.y);
  assert(path[n - 1].x == b.x && path[n - 1].y == b.y);
  for (int i = 1; i < n; ++i)
    assert(steps(path[i - 1], path[i]) == 1 && open_at(g, path[i]));
}

/**
 * @brief Check the routes from one start to every open cell
 *
 * @param g grid
 * @param a start cell
 * @return none
 */
static void check_from(const grid_t *g, cell_t a) {
  static field_t f;
  path_field(&f, g, a);
  for (int i = 0; i < g->width * g->height; ++i)
    if (open_at(g, cell_of(g, i)))
      check_route(g, &f, a, cell_of(g, i));
}

/**
 * @brief Check the routes from every open cell to every other
 *
 * @param g grid
 * @return none
 */
static void check_all(const grid_t *g) {
  for (int i = 0; i < g->width * g->height; ++i)
    if (open_at(g, cell_of(g, i)))
      check_from(g, cell_of(g, i));
}

/**
 * @brief Every start reaches every goal, with walls and without
 *
 * @param none
 * @return none
 */
static void test_every_pair(void) {
  const grid_t open = {4, 4, OPEN};
  check_all(&GRID), check_all(&open);
}

/**
 * @brief Flood an open 64 column grid from its corner
 *
 * @param f field to fill
 * @param height rows, at most 65
 * @return none
 */
static void flood_open(field_t *f, int height) {
  static const char ROW[] = "................................"
                            "................................";
  const char *rows[65];
  for (int i = 0; i < 65; ++i)
    rows[i] = ROW;
  path_field(f, &(grid_t){64, height, rows}, (cell_t){0, 0});
}

/**
 * @brief 4096 cells fit exactly; one more row is refused, not overrun
 *
 * @param none
 * @return none
 */
static void test_size_limit(void) {
  static field_t f;
  flood_open(&f, 64);
  assert(f.dist[PATH_MAX - 1] == 126);
  flood_open(&f, 65);
  assert(f.width == 0 && f.height == 0);
  assert(path_route(&f, (cell_t){0, 0}, path, 32) == 0);
}

int main(void) {
  test_distances(), test_route(), test_route_adjacent();
  test_unreachable(), test_same();
  test_small(), test_solid_start();
  test_every_pair(), test_size_limit();
  return 0;
}
