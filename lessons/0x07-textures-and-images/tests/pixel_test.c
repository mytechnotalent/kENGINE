/**
 * @file pixel_test.c
 * @brief Tests for RGBA pixel offset arithmetic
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

#include "pixel.h"
#include <assert.h>

/**
 * @brief The first pixel is at offset zero
 *
 * @param none
 * @return none
 */
static void test_origin(void) { assert(pixel_offset(0, 0, 64, 64) == 0); }

/**
 * @brief Each step right is one pixel, each row is a full stride
 *
 * @param none
 * @return none
 */
static void test_stride(void) {
  assert(pixel_offset(1, 0, 64, 64) == 4);
  assert(pixel_offset(0, 1, 64, 64) == 64 * 4);
  assert(pixel_offset(1, 2, 64, 64) == (2 * 64 + 1) * 4);
}

/**
 * @brief The last legal pixel is w * h - 1 pixels in
 *
 * @param none
 * @return none
 */
static void test_last(void) {
  assert(pixel_offset(63, 63, 64, 64) == (64 * 64 - 1) * 4);
}

/**
 * @brief Outside the image is rejected, not wrapped
 *
 * @param none
 * @return none
 */
static void test_outside(void) {
  assert(pixel_offset(-1, 0, 64, 64) == -1);
  assert(pixel_offset(0, -1, 64, 64) == -1);
  assert(pixel_offset(64, 0, 64, 64) == -1);
  assert(pixel_offset(0, 64, 64, 64) == -1);
}

int main(void) {
  test_origin();
  test_stride();
  test_last();
  test_outside();
  return 0;
}
