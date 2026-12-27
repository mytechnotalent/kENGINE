/**
 * @file collide_test.c
 * @brief Differential tests for the two counters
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

#include "collide.h"
#include "spatial.h"
#include <assert.h>

// Points used by the randomized comparison.
static Vector2 pts[COLLIDE_MAX];

/**
 * @brief Fill the points with a small deterministic generator
 *
 * @param n count
 * @param seed starting value
 * @return none
 */
static void fill(int n, unsigned seed) {
  for (int i = 0; i < n; ++i) {
    seed = seed * 1664525u + 1013904223u;
    pts[i].x = (float)(seed % 800u);
    seed = seed * 1664525u + 1013904223u;
    pts[i].y = (float)(seed % 450u);
  }
}

/**
 * @brief A small set with known neighbours
 *
 * @param none
 * @return none
 */
static void test_small(void) {
  Vector2 small[3] = {{0, 0}, {3, 0}, {10, 0}};
  assert(count_brute(small, 3, 5.0f) == 2);
  assert(count_hash(small, 3, 5.0f) == 2);
}

/**
 * @brief Empty and single sets
 *
 * @param none
 * @return none
 */
static void test_tiny(void) {
  Vector2 one[1] = {{5, 5}};
  assert(count_brute(one, 0, 5.0f) == 0 && count_hash(one, 0, 5.0f) == 0);
  assert(count_brute(one, 1, 5.0f) == 0 && count_hash(one, 1, 5.0f) == 0);
}

/**
 * @brief Radius zero still counts each point itself
 *
 * @param none
 * @return none
 */
static void test_zero_radius(void) {
  fill(50, 7u);
  assert(count_hash(pts, 50, 0.0f) == count_brute(pts, 50, 0.0f));
}

/**
 * @brief Both counters agree over random clouds and several radii
 *
 * @param none
 * @return none
 */
static void test_agree(void) {
  fill(500, 42u);
  const float radii[] = {10.0f, 40.0f, 120.0f};
  for (int k = 0; k < 3; ++k)
    assert(count_hash(pts, 500, radii[k]) == count_brute(pts, 500, radii[k]));
}

/**
 * @brief Both counters agree at the largest size the demo offers
 *
 * @param none
 * @return none
 */
static void test_agree_full(void) {
  fill(COLLIDE_MAX, 7u);
  int brute = count_brute(pts, COLLIDE_MAX, 30.0f);
  assert(brute > 60000 && count_hash(pts, COLLIDE_MAX, 30.0f) == brute);
}

/**
 * @brief Too many points are reported, not silently dropped
 *
 * @param none
 * @return none
 */
static void test_too_many(void) {
  static Vector2 more[SPATIAL_MAX + 1];
  assert(count_hash(more, SPATIAL_MAX + 1, 1.0f) == -1);
}

int main(void) {
  test_small(), test_tiny();
  test_zero_radius(), test_agree();
  test_agree_full(), test_too_many();
  return 0;
}
