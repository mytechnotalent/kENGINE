/**
 * @file depth_test.c
 * @brief Tests for the depth helpers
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

#include "depth.h"
#include <assert.h>
#include <math.h>

// Tolerance for float comparisons.
#define EPS 0.001f

/**
 * @brief Every comparison function follows its definition
 *
 * @param none
 * @return none
 */
static void test_funcs(void) {
  assert(!depth_test(DEPTH_NEVER, 0.1f, 0.9f));
  assert(depth_test(DEPTH_LESS, 0.1f, 0.9f));
  assert(!depth_test(DEPTH_LESS, 0.9f, 0.1f));
  assert(depth_test(DEPTH_EQUAL, 0.5f, 0.5f));
}

/**
 * @brief The remaining comparisons follow their definitions
 *
 * @param none
 * @return none
 */
static void test_funcs_more(void) {
  assert(depth_test(DEPTH_LEQUAL, 0.5f, 0.5f));
  assert(depth_test(DEPTH_GREATER, 0.9f, 0.1f));
  assert(depth_test(DEPTH_GEQUAL, 0.1f, 0.1f));
  assert(depth_test(DEPTH_ALWAYS, 0.9f, 0.1f));
}

/**
 * @brief The plane distances map to the ends of the depth range
 *
 * @param none
 * @return none
 */
static void test_ends(void) {
  assert(fabsf(depth_linearize(0.0f, 0.1f, 100.0f) - 0.1f) < 0.01f);
  assert(fabsf(depth_linearize(1.0f, 0.1f, 100.0f) - 100.0f) < 0.01f);
}

/**
 * @brief Depth is nonlinear: the middle is much closer than the halfway
 *        distance
 *
 * @param none
 * @return none
 */
static void test_nonlinear(void) {
  float mid = depth_linearize(0.5f, 0.1f, 1000.0f);
  assert(mid < 1.0f);
  assert(depth_linearize(0.9f, 0.1f, 1000.0f) < 10.0f);
}

/**
 * @brief Linearizing and projecting round-trip
 *
 * @param none
 * @return none
 */
static void test_roundtrip(void) {
  for (float z = 1.0f; z < 50.0f; z += 7.0f) {
    float d = depth_from_view(z, 0.1f, 100.0f);
    assert(fabsf(depth_linearize(d, 0.1f, 100.0f) - z) < 0.01f);
  }
}

int main(void) {
  test_funcs(), test_funcs_more();
  test_ends(), test_nonlinear(), test_roundtrip();
  return 0;
}
