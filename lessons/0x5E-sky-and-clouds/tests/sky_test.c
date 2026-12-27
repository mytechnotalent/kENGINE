/**
 * @file sky_test.c
 * @brief Tests for the sky offsets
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

#include "sky.h"
#include <assert.h>
#include <math.h>
#include <stdbool.h>

// Tolerance for float comparisons.
#define EPS 0.01f
// Layer width used by every case.
#define SIZE 512.0f

/**
 * @brief Whether two offsets are equal, also across the seam
 *
 * @param a first offset
 * @param b second offset
 * @return true when equal
 */
static bool same(float a, float b) {
  float d = fabsf(a - b);
  return d < EPS || fabsf(d - SIZE) < EPS;
}

/**
 * @brief A full turn ends at the same place for every layer
 *
 * @param none
 * @return none
 */
static void test_turn(void) {
  float near = sky_layer(1.0f, 7.0f, 50.0f, SIZE);
  float far = sky_layer(1.0f, 7.0f, 400.0f, SIZE);
  assert(same(near, sky_layer(1.0f + SKY_TAU, 7.0f, 50.0f, SIZE)));
  assert(same(far, sky_layer(1.0f + SKY_TAU, 7.0f, 400.0f, SIZE)));
}

/**
 * @brief Turning moves near and far layers by the same distance
 *
 * @param none
 * @return none
 */
static void test_rotation(void) {
  assert(fabsf(sky_layer(0.1f, 0.0f, 50.0f, SIZE) - 73.34f) < EPS);
  assert(fabsf(sky_layer(0.1f, 0.0f, 400.0f, SIZE) - 73.34f) < EPS);
}

/**
 * @brief Walking moves near layers more, and never the farthest sky
 *
 * @param none
 * @return none
 */
static void test_walk(void) {
  assert(fabsf(sky_layer(0.0f, 10.0f, 50.0f, SIZE) - 146.68f) < EPS);
  assert(fabsf(sky_layer(0.0f, 10.0f, 400.0f, SIZE) - 18.33f) < EPS);
  assert(sky_layer(0.0f, 10.0f, INFINITY, SIZE) == 0.0f);
}

/**
 * @brief Negative angles wrap into the range
 *
 * @param none
 * @return none
 */
static void test_negative(void) {
  float o = sky_layer(-0.1f, 0.0f, 50.0f, SIZE);
  assert(o >= 0.0f && o < SIZE && fabsf(o - 438.66f) < EPS);
}

/**
 * @brief The sun moves against the turn and comes back after a full one
 *
 * @param none
 * @return none
 */
static void test_object(void) {
  assert(sky_object(0.5f, 0.5f) == 0.0f);
  assert(fabsf(sky_object(0.0f, 0.1f) + 73.34f) < EPS);
  assert(fabsf(sky_object(0.0f, SKY_TAU - 0.1f) - 73.34f) < EPS);
}

/**
 * @brief Drift advances and wraps
 *
 * @param none
 * @return none
 */
static void test_drift(void) {
  assert(fabsf(sky_drift(462.0f, 1.0f, 100.0f, SIZE) - 50.0f) < EPS);
  float back = sky_drift(50.0f, 1.0f, -100.0f, SIZE);
  assert(back >= 0.0f && back < SIZE && fabsf(back - 462.0f) < EPS);
}

int main(void) {
  test_turn(), test_rotation(), test_walk();
  test_negative(), test_object(), test_drift();
  return 0;
}
