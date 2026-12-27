/**
 * @file arm_test.c
 * @brief Tests for the camera boom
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

#include "arm.h"
#include <assert.h>
#include <math.h>

// Tolerance for float comparisons.
#define EPS 0.001f

/**
 * @brief A new arm is fully extended
 *
 * @param none
 * @return none
 */
static void test_init(void) {
  arm_t a;
  arm_init(&a, 6.0f, 1.0f, 0.4f);
  assert(a.length == 6.0f && a.desired == 6.0f);
}

/**
 * @brief The target is the desired length or the wall minus the margin
 *
 * @param none
 * @return none
 */
static void test_target(void) {
  arm_t a;
  arm_init(&a, 6.0f, 1.0f, 0.5f);
  assert(arm_target(&a, -1.0f) == 6.0f);
  assert(fabsf(arm_target(&a, 5.0f) - 4.5f) < EPS);
  assert(arm_target(&a, 0.2f) == 0.0f);
  assert(arm_target(&a, 100.0f) == 6.0f);
}

/**
 * @brief Pulling in never leaves the eye behind the wall, even for one frame
 *
 * @param none
 * @return none
 */
static void test_pull(void) {
  arm_t a;
  arm_init(&a, 6.0f, 1.0f, 0.4f);
  arm_update(&a, 2.0f, 1.0f / 60.0f);
  assert(fabsf(a.length - 1.6f) < EPS);
  arm_update(&a, 0.9f, 0.0f);
  assert(fabsf(a.length - 0.5f) < EPS);
}

/**
 * @brief Extend a short arm for one step
 *
 * @param none
 * @return remaining gap fraction
 */
static float extend_gap(void) {
  arm_t a;
  arm_init(&a, 6.0f, 1.0f, 0.4f);
  a.length = 2.0f;
  arm_update(&a, -1.0f, 0.1f);
  assert(a.length > 2.0f);
  return (6.0f - a.length) / (6.0f - 2.0f);
}

/**
 * @brief Extending closes only part of the gap in one step
 *
 * @param none
 * @return none
 */
static void test_smooth(void) {
  float gap = extend_gap();
  assert(gap > 0.5f && gap < 0.6f);
}

/**
 * @brief The eye sits at the end of the arm
 *
 * @param none
 * @return none
 */
static void test_eye(void) {
  arm_t a;
  arm_init(&a, 4.0f, 1.0f, 0.0f);
  Vector3 p = arm_eye((Vector3){1, 1, 1}, (Vector3){0, 0, -1}, &a);
  assert(fabsf(p.z + 3.0f) < EPS && p.x == 1.0f);
}

int main(void) {
  test_init(), test_target(), test_pull();
  test_smooth(), test_eye();
  return 0;
}
