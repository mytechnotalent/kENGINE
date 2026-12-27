/**
 * @file texsample_test.c
 * @brief Tests for the CPU texture sampler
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

#include "texsample.h"
#include <assert.h>

// A 4x4 test image, red rising with x and green with y.
static Color pixels[16];

/**
 * @brief Fill the test image
 *
 * @param none
 * @return none
 */
static void fill(void) {
  for (int y = 0; y < 4; ++y)
    for (int x = 0; x < 4; ++x)
      pixels[y * 4 + x] =
          (Color){(unsigned char)(x * 60), (unsigned char)(y * 60), 255, 255};
}

/**
 * @brief Nearest picks the containing texel
 *
 * @param none
 * @return none
 */
static void test_nearest(void) {
  image_t t = {pixels, 4, 4};
  fill();
  assert(tex_nearest(&t, (Vector2){0.1f, 0.1f}, WRAP_REPEAT).r == 0);
  assert(tex_nearest(&t, (Vector2){0.9f, 0.9f}, WRAP_REPEAT).g == 180);
}

/**
 * @brief Wrap modes differ outside the image
 *
 * @param none
 * @return none
 */
static void test_wrap(void) {
  assert(tex_wrap(-1, 4, WRAP_REPEAT) == 3);
  assert(tex_wrap(-1, 4, WRAP_CLAMP) == 0);
  assert(tex_wrap(-1, 4, WRAP_MIRROR) == 0);
  assert(tex_wrap(4, 4, WRAP_MIRROR) == 3);
  assert(tex_wrap(5, 4, WRAP_REPEAT) == 1);
}

/**
 * @brief Bilinear returns exact texels at centers
 *
 * @param none
 * @return none
 */
static void test_bilinear_center(void) {
  image_t t = {pixels, 4, 4};
  fill();
  Color c = tex_bilinear(&t, (Vector2){0.125f, 0.125f}, WRAP_REPEAT);
  assert(c.r == 0 && c.g == 0);
}

/**
 * @brief Bilinear blends between texels
 *
 * @param none
 * @return none
 */
static void test_bilinear_mix(void) {
  image_t t = {pixels, 4, 4};
  fill();
  Color c = tex_bilinear(&t, (Vector2){0.25f, 0.125f}, WRAP_REPEAT);
  assert(c.r == 30);
}

/**
 * @brief Mip levels round to the nearest power of two
 *
 * @param none
 * @return none
 */
static void test_mip(void) {
  assert(tex_mip_level(0.5f) == 0);
  assert(tex_mip_level(1.0f) == 0);
  assert(tex_mip_level(1.5f) == 1);
  assert(tex_mip_level(2.0f) == 1);
  assert(tex_mip_level(4.0f) == 2);
  assert(tex_mip_level(8.0f) == 3);
}

int main(void) {
  test_nearest(), test_wrap();
  test_bilinear_center(), test_bilinear_mix(), test_mip();
  return 0;
}
