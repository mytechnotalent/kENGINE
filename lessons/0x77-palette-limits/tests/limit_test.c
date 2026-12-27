/**
 * @file limit_test.c
 * @brief Tests for palette limiting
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
 * FROM, CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS
 * IN THE SOFTWARE.
 */

#include "limit.h"
#include <assert.h>
#include <math.h>
#include <stddef.h>

// Tolerance for float comparisons.
#define EPS 0.001f

// Two-color test palette.
static const Color PAL[2] = {{0, 0, 0, 255}, {255, 255, 255, 255}};

/**
 * @brief Nearest picks exact and closest entries
 *
 * @param none
 * @return none
 */
static void test_nearest(void) {
  assert(limit_nearest(PAL, 2, BLACK) == 0);
  assert(limit_nearest(PAL, 2, WHITE) == 1);
  assert(limit_nearest(PAL, 2, (Color){250, 250, 250, 255}) == 1);
  assert(limit_nearest(PAL, 2, (Color){10, 10, 10, 255}) == 0);
}

/**
 * @brief An exact image has no error and uses its entries
 *
 * @param none
 * @return none
 */
static void test_exact(void) {
  const Color img[2] = {{0, 0, 0, 255}, {255, 255, 255, 255}};
  limit_stats_t s = limit_analyze(img, 2, PAL, 2);
  assert(s.off == 0 && s.used == 2);
  assert(s.mean_err == 0.0f && s.max_err == 0.0f);
}

/**
 * @brief One off-palette pixel reports its distance
 *
 * @param none
 * @return none
 */
static void test_off(void) {
  const Color img[2] = {{0, 0, 0, 255}, {128, 0, 0, 255}};
  limit_stats_t s = limit_analyze(img, 2, PAL, 2);
  assert(s.off == 1 && s.used == 1);
  assert(fabsf(s.mean_err - 64.0f) < EPS && fabsf(s.max_err - 128.0f) < EPS);
}

/**
 * @brief Reducing snaps to the nearest and is idempotent
 *
 * @param none
 * @return none
 */
static void test_reduce(void) {
  Color img[2] = {{240, 240, 240, 255}, {20, 20, 20, 255}};
  limit_reduce(img, 2, PAL, 2);
  assert(img[0].r == 255 && img[1].r == 0);
  limit_reduce(img, 2, PAL, 2);
  assert(img[0].r == 255 && img[1].r == 0);
}

/**
 * @brief An empty image is all zeros
 *
 * @param none
 * @return none
 */
static void test_empty(void) {
  limit_stats_t s = limit_analyze(NULL, 0, PAL, 2);
  assert(s.off == 0 && s.used == 0 && s.mean_err == 0.0f);
}

int main(void) {
  test_nearest(), test_exact();
  test_off(), test_reduce(), test_empty();
  return 0;
}
