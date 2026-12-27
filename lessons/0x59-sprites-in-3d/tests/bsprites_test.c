/**
 * @file bsprites_test.c
 * @brief Tests for billboards in the raycaster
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

#include "bsprites.h"
#include "raycaster.h"
#include <assert.h>
#include <math.h>

// Tolerance for float comparisons.
#define EPS 0.001f
// View looking east from the origin.
static const Vector2 EYE = {0, 0};
static const Vector2 FWD = {1, 0};
// Screen and sprite defaults.
#define W 800.0f
#define H 450.0f
#define SIZE 1.0f

/**
 * @brief A billboard straight ahead projects to the center
 *
 * @param none
 * @return none
 */
static void test_center(void) {
  projected_t p = project_billboard((Vector2){5, 0}, EYE, FWD, SIZE, W, H);
  assert(p.visible);
  assert(fabsf(p.x - 400.0f) < EPS && fabsf(p.dist - 5.0f) < EPS);
  assert(p.height > 0.0f);
}

/**
 * @brief Right and left of the view map to the expected sides
 *
 * @param none
 * @return none
 */
static void test_sides(void) {
  projected_t r = project_billboard((Vector2){5, 2}, EYE, FWD, SIZE, W, H);
  projected_t l = project_billboard((Vector2){5, -2}, EYE, FWD, SIZE, W, H);
  assert(r.x > 400.0f && l.x < 400.0f);
}

/**
 * @brief Points behind the eye are not visible
 *
 * @param none
 * @return none
 */
static void test_behind(void) {
  projected_t p = project_billboard((Vector2){-5, 0}, EYE, FWD, SIZE, W, H);
  assert(!p.visible);
}

/**
 * @brief Distance shrinks height and pulls the sprite to the center
 *
 * @param none
 * @return none
 */
static void test_distance(void) {
  projected_t near = project_billboard((Vector2){5, 1}, EYE, FWD, SIZE, W, H);
  projected_t far = project_billboard((Vector2){10, 2}, EYE, FWD, SIZE, W, H);
  assert(far.height < near.height);
  assert(fabsf(far.x - near.x) < EPS);
}

/**
 * @brief Sorting is far to near and stable
 *
 * @param none
 * @return none
 */
static void test_sort(void) {
  billboard_t items[3] = {
      {{5, 0}, 1, 0, WHITE}, {{2, 0}, 1, 0, RED}, {{8, 0}, 1, 0, BLUE}};
  sort_billboards(items, 3, EYE, FWD);
  assert(items[0].dist == 8.0f && items[2].dist == 2.0f);
}

/**
 * @brief A sprite column is hidden by nearer walls
 *
 * @param none
 * @return none
 */
static void test_column(void) {
  float depth[4] = {5.0f, 5.0f, 5.0f, 5.0f};
  assert(column_visible(depth, 1, 4.0f));
  assert(!column_visible(depth, 1, 5.0f));
  assert(!column_visible(depth, 1, 6.0f));
}

/**
 * @brief A sprite as tall as a wall covers the same rows as the wall
 *
 * @param none
 * @return none
 */
static void test_wall_scale(void) {
  projected_t p = project_billboard((Vector2){4, 0}, EYE, FWD, 1.0f, W, H);
  assert(fabsf(p.height - project_size(1.0f, 4.0f, W, FOV_TAN)) < EPS);
  assert(fabsf(p.y - H / 2.0f) < EPS);
}

/**
 * @brief A small sprite stands on the floor line of its distance
 *
 * @param none
 * @return none
 */
static void test_floor(void) {
  projected_t p = project_billboard((Vector2){4, 0}, EYE, FWD, 0.5f, W, H);
  float foot = H / 2.0f + project_size(1.0f, 4.0f, W, FOV_TAN) / 2.0f;
  assert(fabsf(p.y + p.height / 2.0f - foot) < 0.01f);
}

int main(void) {
  test_wall_scale(), test_floor();
  test_center(), test_sides();
  test_behind(), test_distance();
  test_sort(), test_column();
  return 0;
}
