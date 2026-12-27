/**
 * @file color_test.c
 * @brief Tests for the color-space conversions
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

#include "color.h"
#include <assert.h>
#include <math.h>

// Tolerance for float comparisons.
#define EPS 0.001f

/**
 * @brief The conversions round-trip and clamp
 *
 * @param none
 * @return none
 */
static void test_roundtrip(void) {
  for (float f = 0.0f; f <= 1.0f; f += 0.1f)
    assert(fabsf(linear_to_srgb(srgb_to_linear(f)) - f) < EPS);
  assert(srgb_to_linear(-1.0f) == 0.0f && srgb_to_linear(2.0f) == 1.0f);
}

/**
 * @brief Encoding is not linear: half is much darker in linear light
 *
 * @param none
 * @return none
 */
static void test_nonlinear(void) {
  assert(fabsf(srgb_to_linear(0.5f) - 0.214f) < 0.01f);
  assert(srgb_to_linear(0.5f) < 0.5f);
  assert(srgb_to_linear(0.25f) < srgb_to_linear(0.5f));
}

/**
 * @brief Both lerps hit the endpoints
 *
 * @param none
 * @return none
 */
static void test_ends(void) {
  assert(color_lerp_srgb(BLACK, WHITE, 0.0f).r == 0);
  assert(color_lerp_srgb(BLACK, WHITE, 1.0f).r == 255);
  assert(color_lerp_linear(BLACK, WHITE, 0.0f).r == 0);
  assert(color_lerp_linear(BLACK, WHITE, 1.0f).r == 255);
}

/**
 * @brief The linear midpoint is much brighter than the sRGB one
 *
 * @param none
 * @return none
 */
static void test_midpoint(void) {
  unsigned char srgb = color_lerp_srgb(BLACK, WHITE, 0.5f).r;
  unsigned char lin = color_lerp_linear(BLACK, WHITE, 0.5f).r;
  assert(srgb == 128);
  assert(lin > 180 && lin < 195);
}

int main(void) {
  test_roundtrip();
  test_nonlinear();
  test_ends(), test_midpoint();
  return 0;
}
