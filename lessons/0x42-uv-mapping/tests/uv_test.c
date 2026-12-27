/**
 * @file uv_test.c
 * @brief Tests for the UV projection helpers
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

#include "uv.h"
#include <assert.h>
#include <math.h>

// Tolerance for float comparisons.
#define EPS 0.001f

/**
 * @brief The xz projection ignores height
 *
 * @param none
 * @return none
 */
static void test_xz(void) {
  Vector2 uv = uv_world_xz((Vector3){2, 99, 4}, 2.0f);
  assert(fabsf(uv.x - 1.0f) < EPS && fabsf(uv.y - 2.0f) < EPS);
}

/**
 * @brief The other two projections ignore their remaining axis
 *
 * @param none
 * @return none
 */
static void test_xy_zy(void) {
  Vector2 a = uv_world_xy((Vector3){2, 4, 99}, 2.0f);
  Vector2 b = uv_world_zy((Vector3){99, 4, 2}, 2.0f);
  assert(fabsf(a.x - 1.0f) < EPS && fabsf(a.y + 2.0f) < EPS);
  assert(fabsf(b.x - 1.0f) < EPS && fabsf(b.y + 2.0f) < EPS);
}

/**
 * @brief A tiling UV lands inside the atlas cell
 *
 * @param none
 * @return none
 */
static void test_atlas(void) {
  Vector2 uv = uv_atlas((Vector2){1.5f, -0.25f}, (Rectangle){10, 20, 4, 8});
  assert(fabsf(uv.x - 12.0f) < EPS && fabsf(uv.y - 26.0f) < EPS);
}

/**
 * @brief Density is texture pixels per world unit
 *
 * @param none
 * @return none
 */
static void test_density(void) {
  assert(fabsf(uv_density(64.0f, 2.0f) - 32.0f) < EPS);
  assert(fabsf(uv_density(64.0f, 4.0f) - 16.0f) < EPS);
}

int main(void) {
  test_xz(), test_xy_zy();
  test_atlas(), test_density();
  return 0;
}
