/**
 * @file pshape_test.c
 * @brief Tests for particle draw geometry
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

#include "pshape.h"
#include "raymath.h"
#include <assert.h>
#include <math.h>

// Tolerance for float comparisons.
#define EPS 0.001f

/**
 * @brief A point is a dot at the position with the base radius
 *
 * @param none
 * @return none
 */
static void test_point(void) {
  pdraw_t d = shape_of(PS_POINT, (Vector2){10, 20}, (Vector2){5, 0}, 8, 0.5f);
  assert(Vector2Equals(d.a, (Vector2){10, 20}));
  assert(Vector2Equals(d.b, d.a));
  assert(fabsf(d.radius - 8) < EPS && fabsf(d.alpha - 0.5f) < EPS);
}

/**
 * @brief A streak trails opposite the velocity by twice the size
 *
 * @param none
 * @return none
 */
static void test_streak(void) {
  pdraw_t d =
      shape_of(PS_STREAK, (Vector2){100, 100}, (Vector2){60, 0}, 10, 1.0f);
  assert(fabsf(d.b.x - 80) < EPS && fabsf(d.b.y - 100) < EPS);
  assert(fabsf(d.radius - 5) < EPS);
}

/**
 * @brief A streak with no velocity collapses to the head
 *
 * @param none
 * @return none
 */
static void test_streak_still(void) {
  pdraw_t d = shape_of(PS_STREAK, (Vector2){5, 5}, (Vector2){0}, 10, 1.0f);
  assert(Vector2Equals(d.a, d.b));
}

/**
 * @brief A ring expands as life falls
 *
 * @param none
 * @return none
 */
static void test_ring(void) {
  pdraw_t full = shape_of(PS_RING, (Vector2){0}, (Vector2){0}, 20, 1.0f);
  pdraw_t half = shape_of(PS_RING, (Vector2){0}, (Vector2){0}, 20, 0.5f);
  pdraw_t dead = shape_of(PS_RING, (Vector2){0}, (Vector2){0}, 20, 0.0f);
  assert(full.radius == 0.0f && half.radius == 10.0f && dead.radius == 20.0f);
}

/**
 * @brief Life outside 0..1 is clamped
 *
 * @param none
 * @return none
 */
static void test_clamp(void) {
  assert(shape_of(PS_POINT, (Vector2){0}, (Vector2){0}, 1, 2.0f).alpha == 1.0f);
  assert(shape_of(PS_POINT, (Vector2){0}, (Vector2){0}, 1, -1.0f).alpha ==
         0.0f);
}

int main(void) {
  test_point(), test_streak();
  test_streak_still(), test_ring(), test_clamp();
  return 0;
}
