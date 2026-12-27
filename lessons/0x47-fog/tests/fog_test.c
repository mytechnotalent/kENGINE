/**
 * @file fog_test.c
 * @brief Tests for the fog functions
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

#include "fog.h"
#include <assert.h>
#include <math.h>

// Tolerance for float comparisons.
#define EPS 0.001f

// Fog used by most cases.
static const fog_t FOG = {{0, 0, 0, 255}, 10.0f, 30.0f, 0.1f};

/**
 * @brief Linear fog goes 0 to 1 across the range
 *
 * @param none
 * @return none
 */
static void test_linear(void) {
  assert(fog_linear(&FOG, 5.0f) == 0.0f);
  assert(fog_linear(&FOG, 10.0f) == 0.0f);
  assert(fabsf(fog_linear(&FOG, 20.0f) - 0.5f) < EPS);
  assert(fog_linear(&FOG, 30.0f) == 1.0f);
  assert(fog_linear(&FOG, 99.0f) == 1.0f);
}

/**
 * @brief An inverted range still returns 0 or 1
 *
 * @param none
 * @return none
 */
static void test_inverted(void) {
  fog_t f = {{0, 0, 0, 255}, 30.0f, 10.0f, 0.1f};
  assert(fog_linear(&f, 5.0f) == 0.0f);
  assert(fog_linear(&f, 50.0f) == 1.0f);
}

/**
 * @brief Exponential fog is monotonic, zero at the eye and near 1 far away
 *
 * @param none
 * @return none
 */
static void test_exp(void) {
  assert(fog_exp(&FOG, 0.0f) == 0.0f);
  assert(fog_exp(&FOG, 10.0f) > fog_exp(&FOG, 5.0f));
  assert(fog_exp(&FOG, 1000.0f) > 0.99f);
}

/**
 * @brief Zero density leaves objects clear
 *
 * @param none
 * @return none
 */
static void test_zero_density(void) {
  fog_t f = {{0, 0, 0, 255}, 10.0f, 30.0f, 0.0f};
  assert(fog_exp(&f, 100.0f) == 0.0f);
}

/**
 * @brief Applying 0, half and 1 reaches the ends and the middle
 *
 * @param none
 * @return none
 */
static void test_apply(void) {
  fog_t f = {{0, 0, 0, 255}, 0, 0, 0};
  Color c = {200, 100, 50, 128};
  assert(fog_apply(&f, c, 0.0f).r == 200);
  assert(fog_apply(&f, c, 1.0f).r == 0 && fog_apply(&f, c, 1.0f).a == 128);
  assert(fog_apply(&f, c, 0.5f).r == 100);
}

int main(void) {
  test_linear(), test_inverted();
  test_exp(), test_zero_density(), test_apply();
  return 0;
}
