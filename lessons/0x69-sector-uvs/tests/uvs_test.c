/**
 * @file uvs_test.c
 * @brief Tests for the world-aligned UVs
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

#include "uvs.h"
#include <assert.h>
#include <math.h>

// Tolerance for float comparisons.
#define EPS 0.001f

/**
 * @brief U spans the edge length and V the world heights
 *
 * @param none
 * @return none
 */
static void test_span(void) {
  wuv_t w = {{0, 0}, {3, 0}, 2.0f, 5.0f, 1.0f, {0, 0}};
  Vector2 uv[4];
  wall_uvs(uv, &w);
  assert(fabsf(uv[0].x) < EPS && fabsf(uv[1].x - 3.0f) < EPS);
  assert(fabsf(uv[0].y - 2.0f) < EPS && fabsf(uv[2].y - 5.0f) < EPS);
}

/**
 * @brief The texture scale divides both axes
 *
 * @param none
 * @return none
 */
static void test_scale(void) {
  wuv_t w = {{0, 0}, {4, 0}, 0.0f, 2.0f, 2.0f, {0, 0}};
  Vector2 uv[4];
  wall_uvs(uv, &w);
  assert(fabsf(uv[1].x - 2.0f) < EPS && fabsf(uv[2].y - 1.0f) < EPS);
}

/**
 * @brief The offset shifts both axes
 *
 * @param none
 * @return none
 */
static void test_offset(void) {
  wuv_t w = {{0, 0}, {2, 0}, 0.0f, 1.0f, 1.0f, {0.5f, 0.25f}};
  Vector2 uv[4];
  wall_uvs(uv, &w);
  assert(fabsf(uv[0].x - 0.5f) < EPS && fabsf(uv[0].y - 0.25f) < EPS);
  assert(fabsf(uv[1].x - 2.5f) < EPS);
}

/**
 * @brief A zero-length edge has equal U values
 *
 * @param none
 * @return none
 */
static void test_degenerate(void) {
  wuv_t w = {{1, 1}, {1, 1}, 0.0f, 1.0f, 1.0f, {0, 0}};
  Vector2 uv[4];
  wall_uvs(uv, &w);
  assert(fabsf(uv[0].x - uv[1].x) < EPS);
}

/**
 * @brief Flat UVs project xz with scale and offset
 *
 * @param none
 * @return none
 */
static void test_flat(void) {
  Vector2 uv = flat_uv((Vector2){3, 5}, 2.0f, (Vector2){1, 1});
  assert(fabsf(uv.x - 2.5f) < EPS && fabsf(uv.y - 3.5f) < EPS);
}

/**
 * @brief Two walls with different bottoms agree at a shared height
 *
 * @param none
 * @return none
 */
static void test_aligned(void) {
  wuv_t low = {{0, 0}, {1, 0}, 0.0f, 4.0f, 1.0f, {0, 0}};
  wuv_t high = {{1, 0}, {2, 0}, 0.4f, 4.0f, 1.0f, {0, 0}};
  Vector2 a[4], b[4];
  wall_uvs(a, &low), wall_uvs(b, &high);
  assert(fabsf(wall_v(&low, 2.0f) - wall_v(&high, 2.0f)) < EPS);
  assert(fabsf(a[2].y - b[3].y) < EPS && fabsf(b[0].y - 0.4f) < EPS);
}

int main(void) {
  test_span(), test_scale();
  test_offset(), test_degenerate(), test_flat();
  test_aligned();
  return 0;
}
