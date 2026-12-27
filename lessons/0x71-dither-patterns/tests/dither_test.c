/**
 * @file dither_test.c
 * @brief Tests for palette dithering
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

#include "dither.h"
#include <assert.h>
#include <math.h>
#include <stdlib.h>

// Two-color palette used by most cases.
static const Color BW[2] = {{0, 0, 0, 255}, {255, 255, 255, 255}};
// 8x8 scratch image.
#define N 8
static Color src[N * N];
static Color dst[N * N];

/**
 * @brief Fill the source with one color
 *
 * @param c color
 * @return none
 */
static void fill(Color c) {
  for (int i = 0; i < N * N; ++i)
    src[i] = c;
}

/**
 * @brief Quantizing picks exact and nearest entries
 *
 * @param none
 * @return none
 */
static void test_quantize(void) {
  assert(quantize(BW, 2, BLACK).r == 0);
  assert(quantize(BW, 2, WHITE).r == 255);
  assert(quantize(BW, 2, (Color){240, 240, 240, 255}).r == 255);
  assert(quantize(BW, 2, (Color){20, 20, 20, 255}).r == 0);
}

/**
 * @brief Count one dithered pixel
 *
 * @param x column
 * @param y row
 * @param black black counter
 * @param white white counter
 * @return none
 */
static void count_px(int x, int y, int *black, int *white) {
  Color c = quantize_dither(BW, 2, (Color){128, 128, 128, 255}, x, y);
  *black += c.r == 0;
  *white += c.r == 255;
}

/**
 * @brief The ordered pattern produces both colors for a mid tone
 *
 * @param none
 * @return none
 */
static void test_ordered(void) {
  int black = 0, white = 0;
  for (int y = 0; y < 4; ++y)
    for (int x = 0; x < 4; ++x)
      count_px(x, y, &black, &white);
  assert(black > 0 && white > 0);
}

/**
 * @brief Sum the red channel and check the palette
 *
 * @param none
 * @return total red
 */
static int sum_red(void) {
  int sum = 0;
  for (int i = 0; i < N * N; ++i) {
    assert(dst[i].r == 0 || dst[i].r == 255);
    sum += dst[i].r;
  }
  return sum;
}

/**
 * @brief Error diffusion keeps only palette colors and the average
 *
 * @param none
 * @return none
 */
static void test_diffuse(void) {
  fill((Color){128, 128, 128, 255});
  diffuse(BW, 2, src, dst, N, N);
  assert(abs(sum_red() / (N * N) - 128) < 8);
}

/**
 * @brief A uniform image quantizes to itself when it is in the palette
 *
 * @param none
 * @return none
 */
static void test_uniform(void) {
  fill(WHITE);
  diffuse(BW, 2, src, dst, N, N);
  for (int i = 0; i < N * N; ++i)
    assert(dst[i].r == 255);
}

/**
 * @brief A one-color palette accepts everything
 *
 * @param none
 * @return none
 */
static void test_single(void) {
  const Color one[1] = {{10, 20, 30, 255}};
  fill((Color){200, 100, 0, 255});
  diffuse(one, 1, src, dst, N, N);
  for (int i = 0; i < N * N; ++i)
    assert(dst[i].r == 10 && dst[i].b == 30);
}

/**
 * @brief Average red of a 4x4 ordered cell of one gray
 *
 * @param g gray level
 * @return average from 0 to 255
 */
static int ordered_average(int g) {
  Color c = {(unsigned char)g, (unsigned char)g, (unsigned char)g, 255};
  int sum = 0;
  for (int i = 0; i < 16; ++i)
    sum += quantize_dither(BW, 2, c, i % 4, i / 4).r;
  return sum / 16;
}

/**
 * @brief The ordered pattern keeps the average of every gray
 *
 * @param none
 * @return none
 */
static void test_ordered_average(void) {
  assert(fabsf(dither_spread(BW, 2) - 255.0f) < 0.01f);
  assert(dither_spread(BW, 1) == 0.0f);
  for (int g = 0; g < 256; ++g)
    assert(abs(ordered_average(g) - g) <= 9);
}

int main(void) {
  test_quantize(), test_ordered(), test_ordered_average();
  test_diffuse(), test_uniform(), test_single();
  return 0;
}
