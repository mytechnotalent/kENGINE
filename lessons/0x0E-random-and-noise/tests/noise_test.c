/**
 * @file noise_test.c
 * @brief Tests for 1D value noise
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

#include "noise.h"
#include <assert.h>
#include <math.h>

// Samples used by the range and continuity tests.
static const float XS[] = {-3.7f, -0.5f, 0.0f, 0.25f, 1.9f, 42.0f};

/**
 * @brief Values stay in [0, 1)
 *
 * @param none
 * @return none
 */
static void test_range(void) {
  for (int i = 0; i < 6; ++i) {
    float v = noise_value(XS[i], 1u);
    assert(v >= 0.0f && v < 1.0f);
  }
}

/**
 * @brief A lattice value close to 1 never rounds up to 1
 *
 * @param none
 * @return none
 */
static void test_below_one(void) {
  assert(noise_value(198564.0f, 238u) < 1.0f);
}

/**
 * @brief The same input gives the same output
 *
 * @param none
 * @return none
 */
static void test_repeat(void) {
  assert(noise_value(12.34f, 7u) == noise_value(12.34f, 7u));
}

/**
 * @brief Different seeds give different curves
 *
 * @param none
 * @return none
 */
static void test_seed(void) {
  assert(noise_value(5.5f, 1u) != noise_value(5.5f, 2u));
}

/**
 * @brief Tiny steps change the value little
 *
 * @param none
 * @return none
 */
static void test_continuous(void) {
  for (int i = 0; i < 6; ++i) {
    float a = noise_value(XS[i], 3u);
    float b = noise_value(XS[i] + 0.001f, 3u);
    assert(fabsf(a - b) < 0.01f);
  }
}

/**
 * @brief Between two lattice points the value stays between their values
 *
 * @param none
 * @return none
 */
static void test_between(void) {
  float a = noise_value(2.0f, 4u), b = noise_value(3.0f, 4u);
  float mid = noise_value(2.5f, 4u);
  assert(mid >= fminf(a, b) && mid <= fmaxf(a, b));
}

int main(void) {
  test_range(), test_below_one(), test_repeat(), test_seed();
  test_continuous(), test_between();
  return 0;
}
