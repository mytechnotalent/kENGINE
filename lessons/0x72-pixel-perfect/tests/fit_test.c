/**
 * @file fit_test.c
 * @brief Tests for integer scaling and snapping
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

#include "fit.h"
#include <assert.h>
#include <math.h>

// Tolerance for float comparisons.
#define EPS 0.001f

/**
 * @brief A matching aspect fills the window by an integer scale
 *
 * @param none
 * @return none
 */
static void test_exact(void) {
  fit_t f = fit_integer(160, 90, 800, 450);
  assert(f.scale == 5 && f.w == 800 && f.h == 450);
  assert(f.x == 0 && f.y == 0);
}

/**
 * @brief A taller window leaves side bars
 *
 * @param none
 * @return none
 */
static void test_pillarbox(void) {
  fit_t f = fit_integer(160, 90, 800, 400);
  assert(f.scale == 4 && f.w == 640 && f.h == 360);
  assert(f.x == 80 && f.y == 20);
}

/**
 * @brief A source larger than the window keeps scale 1 and centers
 *
 * @param none
 * @return none
 */
static void test_overflow(void) {
  fit_t f = fit_integer(160, 90, 100, 100);
  assert(f.scale == 1 && f.x == -30 && f.y == 5);
}

/**
 * @brief Degenerate sizes give an empty rectangle
 *
 * @param none
 * @return none
 */
static void test_degenerate(void) {
  fit_t f = fit_integer(0, 90, 800, 450);
  assert(f.w == 0 && f.h == 0);
}

/**
 * @brief Snapping rounds to the nearest art pixel
 *
 * @param none
 * @return none
 */
static void test_snap(void) {
  Vector2 p = snap_to_grid((Vector2){10.2f, 7.8f}, 4.0f);
  assert(fabsf(p.x - 12.0f) < EPS && fabsf(p.y - 8.0f) < EPS);
  Vector2 q = snap_to_grid((Vector2){3.0f, -5.0f}, 4.0f);
  assert(fabsf(q.x - 4.0f) < EPS && fabsf(q.y + 4.0f) < EPS);
}

/**
 * @brief Scale 1 is the identity
 *
 * @param none
 * @return none
 */
static void test_identity(void) {
  Vector2 p = snap_to_grid((Vector2){2.4f, 2.6f}, 1.0f);
  assert(fabsf(p.x - 2.0f) < EPS && fabsf(p.y - 3.0f) < EPS);
}

int main(void) {
  test_exact(), test_pillarbox();
  test_overflow(), test_degenerate();
  test_snap(), test_identity();
  return 0;
}
