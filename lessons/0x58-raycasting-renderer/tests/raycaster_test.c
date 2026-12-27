/**
 * @file raycaster_test.c
 * @brief Tests for the grid raycast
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

#include "raycaster.h"
#include <assert.h>
#include <math.h>

// Tolerance for float comparisons.
#define EPS 0.001f
// 5x5 room with a one-cell wall ring.
static const char *const ROWS[] = {"#####", "#...#", "#...#", "#...#", "#####"};
// Grid over the map.
static const mapgrid_t GRID = {5, 5, ROWS};
// Origin in the middle of the open room.
static const Vector2 ORIGIN = {1.5f, 1.5f};

/**
 * @brief Axis rays hit the expected walls at the expected distance
 *
 * @param none
 * @return none
 */
static void test_axes(void) {
  hit_t e = cast_ray(&GRID, ORIGIN, (Vector2){1, 0}, 10.0f);
  assert(e.hit && e.side == 0 && fabsf(e.dist - 2.5f) < EPS);
  assert(e.x == 4 && fabsf(e.tex - 0.5f) < EPS);
  hit_t s = cast_ray(&GRID, ORIGIN, (Vector2){0, 1}, 10.0f);
  assert(s.hit && s.side == 1 && fabsf(s.dist - 2.5f) < EPS);
  assert(fabsf(s.tex - 0.5f) < EPS);
}

/**
 * @brief Negative directions hit the near walls
 *
 * @param none
 * @return none
 */
static void test_backwards(void) {
  hit_t w = cast_ray(&GRID, ORIGIN, (Vector2){-1, 0}, 10.0f);
  hit_t n = cast_ray(&GRID, ORIGIN, (Vector2){0, -1}, 10.0f);
  assert(w.hit && fabsf(w.dist - 0.5f) < EPS);
  assert(n.hit && fabsf(n.dist - 0.5f) < EPS);
}

/**
 * @brief A diagonal ray travels farther to the same wall
 *
 * @param none
 * @return none
 */
static void test_diagonal(void) {
  Vector2 dir = {0.7071f, 0.7071f};
  hit_t h = cast_ray(&GRID, ORIGIN, dir, 10.0f);
  assert(h.hit && h.x == 4 && h.side == 0);
  assert(fabsf(h.dist - 2.5f / 0.7071f) < 0.01f);
}

/**
 * @brief A short maximum reports no hit
 *
 * @param none
 * @return none
 */
static void test_limit(void) {
  hit_t h = cast_ray(&GRID, ORIGIN, (Vector2){1, 0}, 1.0f);
  assert(!h.hit);
}

/**
 * @brief The middle column looks forward, the edges half the field of view
 * aside
 *
 * @param none
 * @return none
 */
static void test_column_ray(void) {
  Vector2 mid = column_ray((Vector2){1, 0}, 400, 800, 0.5f);
  Vector2 left = column_ray((Vector2){1, 0}, 0, 800, 0.5f);
  Vector2 right = column_ray((Vector2){1, 0}, 800, 800, 0.5f);
  assert(mid.x == 1.0f && mid.y == 0.0f);
  assert(left.x == 1.0f && fabsf(left.y + 0.5f) < EPS);
  assert(right.x == 1.0f && fabsf(right.y - 0.5f) < EPS);
}

/**
 * @brief A flat wall ahead has the same distance in every column
 *
 * @param none
 * @return none
 */
static void test_flat_wall(void) {
  for (int x = 0; x <= 800; x += 100) {
    Vector2 dir = column_ray((Vector2){1, 0}, (float)x, 800, 0.15f);
    hit_t h = cast_ray(&GRID, (Vector2){1.5f, 2.5f}, dir, 10.0f);
    assert(h.x == 4 && fabsf(h.dist - 2.5f) < EPS);
  }
}

/**
 * @brief Twice the distance halves the size on screen
 *
 * @param none
 * @return none
 */
static void test_size(void) {
  assert(fabsf(project_size(1, 1, 800, 0.5f) - 800.0f) < EPS);
  assert(fabsf(project_size(1, 2, 800, 0.5f) - 400.0f) < EPS);
  assert(project_size(1, 0, 800, 0.5f) < 100000.0f);
}

/**
 * @brief Sliding checks column and row in the right order
 *
 * @param none
 * @return none
 */
static void test_slide(void) {
  static const char *const rows[] = {"#####", "#..##", "#####"};
  mapgrid_t g = {5, 3, rows};
  Vector2 a = map_slide(&g, (Vector2){1.5f, 1.5f}, (Vector2){0.0f, 0.75f});
  assert(a.x == 1.5f && a.y == 1.5f);
  Vector2 b = map_slide(&g, (Vector2){1.5f, 1.5f}, (Vector2){1.0f, 1.0f});
  assert(b.x == 2.5f && b.y == 1.5f);
}

int main(void) {
  test_slide();
  test_column_ray(), test_flat_wall(), test_size();
  test_axes(), test_backwards();
  test_diagonal(), test_limit();
  return 0;
}
