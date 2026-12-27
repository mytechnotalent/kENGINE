/**
 * @file postfx_test.c
 * @brief Tests for the post-processing helpers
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

#include "postfx.h"
#include <assert.h>
#include <math.h>
#include <stdlib.h>

// Tolerance for float comparisons.
#define EPS 0.001f
// Kernel radius used by the blur tests.
#define RADIUS 4

// An 8-byte test row, flat in the middle and bright on one side.
static const unsigned char ROW[16] = {10,  10, 10, 10, 10, 10, 10, 10,
                                      200, 10, 10, 10, 10, 10, 10, 10};

/**
 * @brief Sum of the weights, checking symmetry on the way
 *
 * @param w weights
 * @return sum
 */
static float checked_sum(const float *w) {
  float sum = 0.0f;
  for (int i = 0; i <= 2 * RADIUS; ++i) {
    sum += w[i];
    assert(fabsf(w[i] - w[2 * RADIUS - i]) < EPS);
  }
  return sum;
}

/**
 * @brief Weights are symmetric, normalized and peaked in the middle
 *
 * @param none
 * @return none
 */
static void test_weights(void) {
  float w[2 * RADIUS + 1];
  assert(blur_weights(w, RADIUS, 2.0f) == 2 * RADIUS + 1);
  assert(fabsf(checked_sum(w) - 1.0f) < EPS);
  assert(w[RADIUS] > w[0]);
}

/**
 * @brief Whether every byte of an array is a value
 *
 * @param a array
 * @param n length
 * @param v value
 * @return true when all match
 */
static bool all(const unsigned char *a, int n, unsigned char v) {
  for (int i = 0; i < n; ++i)
    if (a[i] != v)
      return false;
  return true;
}

/**
 * @brief Blur a constant row into out
 *
 * @param out receives the result
 * @return none
 */
static void blur_constant(unsigned char *out) {
  unsigned char in[8];
  float w[2 * RADIUS + 1];
  for (int i = 0; i < 8; ++i)
    in[i] = 77;
  blur_weights(w, RADIUS, 2.0f);
  blur_1d(in, out, 8, w, RADIUS);
}

/**
 * @brief A constant row is unchanged by blurring
 *
 * @param none
 * @return none
 */
static void test_constant(void) {
  unsigned char out[8];
  blur_constant(out);
  assert(all(out, 8, 77));
}

/**
 * @brief Sum of an array
 *
 * @param a array
 * @param n length
 * @return total
 */
static int total(const unsigned char *a, int n) {
  int sum = 0;
  for (int i = 0; i < n; ++i)
    sum += a[i];
  return sum;
}

/**
 * @brief The impulse spreads but its total energy is kept
 *
 * @param none
 * @return none
 */
static void test_energy(void) {
  unsigned char out[16];
  float w[2 * RADIUS + 1];
  blur_weights(w, RADIUS, 2.0f);
  blur_1d(ROW, out, 16, w, RADIUS);
  assert(out[8] < 200 && out[7] > 10);
  assert(abs(total(ROW, 16) - total(out, 16)) <= 16);
}

/**
 * @brief Luma weights green most and black least
 *
 * @param none
 * @return none
 */
static void test_luma(void) {
  assert(luma(WHITE) > 254.0f && luma(BLACK) == 0.0f);
  assert(luma((Color){0, 255, 0, 255}) > luma((Color){255, 0, 0, 255}));
}

/**
 * @brief Grading at the ends is identity and full gray
 *
 * @param none
 * @return none
 */
static void test_grade(void) {
  Color c = {200, 100, 50, 128};
  assert(grade(c, 0.0f).r == 200);
  Color g = grade(c, 1.0f);
  assert(g.r == g.g && g.g == g.b && g.a == 128);
}

/**
 * @brief The vignette is 1 at the center and 0 strength disables it
 *
 * @param none
 * @return none
 */
static void test_vignette(void) {
  assert(vignette_at((Vector2){0.5f, 0.5f}, 1.0f) == 1.0f);
  assert(vignette_at((Vector2){0.0f, 0.0f}, 1.0f) < 0.7f);
  assert(vignette_at((Vector2){0.0f, 0.0f}, 0.0f) == 1.0f);
}

int main(void) {
  test_weights(), test_constant();
  test_energy(), test_luma();
  test_grade(), test_vignette();
  return 0;
}
