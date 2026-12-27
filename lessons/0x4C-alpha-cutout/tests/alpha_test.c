/**
 * @file alpha_test.c
 * @brief Tests for alpha testing and dithering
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

#include "alpha.h"
#include <assert.h>

/**
 * @brief The threshold is inclusive
 *
 * @param none
 * @return none
 */
static void test_pass(void) {
  assert(alpha_pass(0, 0) && alpha_pass(255, 0));
  assert(!alpha_pass(127, 128) && alpha_pass(128, 128));
  assert(!alpha_pass(254, 255) && alpha_pass(255, 255));
}

/**
 * @brief The Bayer matrix holds each value exactly once
 *
 * @param none
 * @return none
 */
static void test_bayer_values(void) {
  int seen[16] = {0};
  for (int y = 0; y < 4; ++y)
    for (int x = 0; x < 4; ++x)
      ++seen[bayer4(x, y)];
  for (int i = 0; i < 16; ++i)
    assert(seen[i] == 1);
}

/**
 * @brief Coordinates wrap and negative positions work
 *
 * @param none
 * @return none
 */
static void test_bayer_wrap(void) {
  assert(bayer4(5, -1) == bayer4(1, 3));
  assert(bayer4(-3, 2) == bayer4(1, 2));
}

/**
 * @brief Dithering keeps nothing at 0 and everything at 255
 *
 * @param none
 * @return none
 */
static void test_dither_ends(void) {
  for (int y = 0; y < 4; ++y)
    for (int x = 0; x < 4; ++x) {
      assert(!dither_keep(0, x, y));
      assert(dither_keep(255, x, y));
    }
}

/**
 * @brief Half alpha keeps half of the 16 pattern positions
 *
 * @param none
 * @return none
 */
static void test_dither_half(void) {
  int kept = 0;
  for (int y = 0; y < 4; ++y)
    for (int x = 0; x < 4; ++x)
      kept += dither_keep(128, x, y);
  assert(kept == 8);
}

/**
 * @brief Names are bounded
 *
 * @param none
 * @return none
 */
static void test_names(void) {
  assert(alpha_name(ALPHA_CUTOUT)[0] == 'c');
  assert(alpha_name((alpha_mode_t)99)[0] == '?');
}

int main(void) {
  test_pass(), test_bayer_values();
  test_bayer_wrap(), test_dither_ends(), test_dither_half(), test_names();
  return 0;
}
