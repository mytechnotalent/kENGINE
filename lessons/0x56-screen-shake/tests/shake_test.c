/**
 * @file shake_test.c
 * @brief Tests for the screen shake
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

#include "shake.h"
#include <assert.h>
#include <math.h>

// Tolerance for float comparisons.
#define EPS 0.001f

/**
 * @brief A shake with some trauma
 *
 * @param trauma starting trauma
 *
 * @return shake
 */
static shake_t with_trauma(float trauma) {
  shake_t s;
  shake_init(&s, 2.0f, 10.0f, 3.0f);
  shake_add(&s, trauma);
  return s;
}

/**
 * @brief Trauma starts empty and adds clamp
 *
 * @param none
 * @return none
 */
static void test_trauma(void) {
  shake_t s = with_trauma(0.0f);
  assert(s.trauma == 0.0f);
  shake_add(&s, 0.4f), shake_add(&s, 0.9f);
  assert(s.trauma == 1.0f);
}

/**
 * @brief Trauma decays over time
 *
 * @param none
 * @return none
 */
static void test_decay(void) {
  shake_t s = with_trauma(1.0f);
  shake_update(&s, 0.25f);
  assert(fabsf(s.trauma - 0.5f) < EPS);
}

/**
 * @brief Trauma reaches zero and stays there
 *
 * @param none
 * @return none
 */
static void test_decay_done(void) {
  shake_t s = with_trauma(1.0f);
  shake_update(&s, 10.0f);
  assert(s.trauma == 0.0f);
}

/**
 * @brief The visible amount is trauma squared
 *
 * @param none
 * @return none
 */
static void test_amount(void) {
  shake_t s;
  shake_init(&s, 1.0f, 10.0f, 3.0f);
  shake_add(&s, 0.5f);
  assert(fabsf(shake_amount(&s) - 0.25f) < EPS);
}

/**
 * @brief Check one noise sample against bounds and the previous value
 *
 * @param prev previous sample
 * @param t time
 * @return this sample
 */
static float check_noise(float prev, float t) {
  float v = shake_noise(1.0f, t);
  assert(v >= -1.0f && v <= 1.0f);
  assert(fabsf(v - prev) < 0.2f);
  return v;
}

/**
 * @brief Noise is bounded and continuous
 *
 * @param none
 * @return none
 */
static void test_noise(void) {
  float prev = shake_noise(1.0f, 0.0f);
  for (float t = 0.01f; t < 5.0f; t += 0.01f)
    prev = check_noise(prev, t);
}

/**
 * @brief The noise depends on the seed
 *
 * @param none
 * @return none
 */
static void test_noise_seed(void) {
  float a = shake_noise(1.0f, 2.3f), b = shake_noise(2.0f, 2.3f);
  assert(fabsf(a - b) > 0.001f);
  assert(fabsf(shake_noise(1.0f, 19.3f) - b) > 0.001f);
}

/**
 * @brief Offsets and angles are zero at rest
 *
 * @param none
 * @return none
 */
static void test_rest(void) {
  shake_t s;
  shake_init(&s, 1.0f, 10.0f, 3.0f);
  assert(shake_offset(&s).x == 0.0f && shake_angle(&s) == 0.0f);
}

/**
 * @brief Offsets and angles are bounded when shaking
 *
 * @param none
 * @return none
 */
static void test_bounds(void) {
  shake_t s;
  shake_init(&s, 1.0f, 10.0f, 3.0f);
  shake_add(&s, 1.0f);
  Vector2 o = shake_offset(&s);
  assert(fabsf(o.x) <= 10.0f && fabsf(o.y) <= 10.0f);
  assert(fabsf(shake_angle(&s)) <= 3.0f);
}

int main(void) {
  test_trauma(), test_decay(), test_decay_done(), test_amount();
  test_noise(), test_noise_seed();
  test_rest(), test_bounds();
  return 0;
}
