/**
 * @file motion_test.c
 * @brief Tests for 1D wrapping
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

#include "motion.h"
#include <assert.h>
#include <math.h>

// Bounds used by every case.
static const float MIN = 20.0f, MAX = 780.0f;

/**
 * @brief A step inside does not wrap
 *
 * @param none
 * @return none
 */
static void test_inside(void) {
  assert(motion_wrap(400.0f, 5.0f, MIN, MAX) == 405.0f);
}

/**
 * @brief Passing the right edge keeps the overshoot
 *
 * @param none
 * @return none
 */
static void test_right_wrap(void) {
  assert(motion_wrap(790.0f, 20.0f, MIN, MAX) == 50.0f);
}

/**
 * @brief Passing the left edge wraps to the right side
 *
 * @param none
 * @return none
 */
static void test_left_wrap(void) {
  assert(motion_wrap(25.0f, -20.0f, MIN, MAX) == 765.0f);
}

/**
 * @brief A step longer than the span still lands in range
 *
 * @param none
 * @return none
 */
static void test_many_spans(void) {
  assert(motion_wrap(400.0f, 2000.0f, MIN, MAX) == 120.0f);
}

/**
 * @brief Position after one second of equal steps
 *
 * @param fps steps in the second
 * @param dx distance moved per step
 * @return final x
 */
static float one_second(int fps, float dx) {
  float x = 100.0f;
  for (int i = 0; i < fps; ++i)
    x = motion_wrap(x, dx, MIN, MAX);
  return x;
}

/**
 * @brief Timed motion covers the same distance at any frame rate
 *
 * @param none
 * @return none
 */
static void test_dt_equivalence(void) {
  assert(fabsf(one_second(60, 300.0f / 60.0f) - 400.0f) < 0.01f);
  assert(fabsf(one_second(15, 300.0f / 15.0f) - 400.0f) < 0.01f);
  assert(fabsf(one_second(120, 300.0f / 120.0f) - 400.0f) < 0.01f);
}

/**
 * @brief Naive motion depends on the frame rate
 *
 * @param none
 * @return none
 */
static void test_naive_drifts(void) {
  assert(fabsf(one_second(15, 300.0f / 60.0f) - 175.0f) < 0.01f);
}

int main(void) {
  test_inside(), test_right_wrap(), test_left_wrap();
  test_many_spans(), test_dt_equivalence(), test_naive_drifts();
  return 0;
}
