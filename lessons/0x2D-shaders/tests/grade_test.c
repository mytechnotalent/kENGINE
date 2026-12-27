/**
 * @file grade_test.c
 * @brief Tests for the CPU reference of the CRT effect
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

#include "grade.h"
#include <assert.h>

// A mid-tone test color.
static const Color IN = {100, 150, 200, 255};

/**
 * @brief Zero strength leaves the color unchanged
 *
 * @param none
 * @return none
 */
static void test_identity(void) {
  Color out = grade_pixel(IN, (Vector2){0.3f, 0.7f}, 1.0f, 0.0f);
  assert(out.r == IN.r && out.g == IN.g && out.b == IN.b);
  assert(out.a == IN.a);
}

/**
 * @brief The center is brighter than a corner
 *
 * @param none
 * @return none
 */
static void test_vignette(void) {
  Color center = grade_pixel(WHITE, (Vector2){0.5f, 0.5f}, 0.0f, 1.0f);
  Color corner = grade_pixel(WHITE, (Vector2){0.05f, 0.05f}, 0.0f, 1.0f);
  assert(center.r > corner.r);
}

/**
 * @brief Time changes the scanline phase
 *
 * @param none
 * @return none
 */
static void test_time(void) {
  Color a = grade_pixel(WHITE, (Vector2){0.5f, 0.5f}, 0.0f, 1.0f);
  Color b = grade_pixel(WHITE, (Vector2){0.5f, 0.5f}, 1.0f, 1.0f);
  assert(a.r != b.r);
}

/**
 * @brief Extreme multipliers still clamp to a byte
 *
 * @param none
 * @return none
 */
static void test_clamp(void) {
  Color out = grade_pixel(WHITE, (Vector2){0.5f, 0.5f}, 0.0f, -5.0f);
  assert(out.r == 255 && out.g == 255 && out.b == 255);
}

int main(void) {
  test_identity(), test_vignette();
  test_time(), test_clamp();
  return 0;
}
