/**
 * @file rng_test.c
 * @brief Tests for the pseudo-random generator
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

#include "rng.h"
#include <assert.h>
#include <limits.h>
#include <stdbool.h>

/**
 * @brief Same seed, same sequence
 *
 * @param none
 * @return none
 */
static void test_same_seed(void) {
  rng_t a, b;
  rng_seed(&a, 7), rng_seed(&b, 7);
  for (int i = 0; i < 100; ++i)
    assert(rng_next(&a) == rng_next(&b));
}

/**
 * @brief Different seeds diverge
 *
 * @param none
 * @return none
 */
static void test_diff_seed(void) {
  rng_t a, b;
  rng_seed(&a, 7), rng_seed(&b, 8);
  assert(rng_next(&a) != rng_next(&b));
}

/**
 * @brief The sequence is pinned to known values
 *
 * @param none
 * @return none
 */
static void test_golden(void) {
  rng_t r;
  rng_seed(&r, 1);
  assert(rng_next(&r) == 0x3c88596cu);
  assert(rng_next(&r) == 0x5e8885dbu);
  assert(rng_next(&r) == 0x8116017eu);
}

/**
 * @brief Integer ranges are inclusive
 *
 * @param none
 * @return none
 */
static void test_range(void) {
  rng_t r;
  rng_seed(&r, 3);
  for (int i = 0; i < 1000; ++i) {
    int v = rng_range(&r, -5, 5);
    assert(v >= -5 && v <= 5);
  }
}

/**
 * @brief An empty range collapses to min
 *
 * @param none
 * @return none
 */
static void test_range_empty(void) {
  rng_t r;
  rng_seed(&r, 3);
  assert(rng_range(&r, 4, 4) == 4);
  assert(rng_range(&r, 9, 2) == 9);
}

/**
 * @brief Floats stay in [0, 1)
 *
 * @param none
 * @return none
 */
static void test_float(void) {
  rng_t r;
  rng_seed(&r, 5);
  for (int i = 0; i < 1000; ++i) {
    float v = rng_float(&r);
    assert(v >= 0.0f && v < 1.0f);
  }
}

/**
 * @brief Whether a run of coin flips strictly alternates
 *
 * @param seed starting value
 * @return true when no value ever repeats
 */
static bool alternates(uint32_t seed) {
  rng_t r = {seed};
  int last = rng_range(&r, 0, 1), repeats = 0;
  for (int i = 0, v; i < 100; ++i, last = v)
    repeats += (v = rng_range(&r, 0, 1)) == last;
  return repeats == 0;
}

/**
 * @brief Small ranges do not expose the weak low bits
 *
 * @param none
 * @return none
 */
static void test_coin(void) {
  for (uint32_t seed = 1; seed <= 10; ++seed)
    assert(!alternates(seed));
}

/**
 * @brief The widest possible range stays defined
 *
 * @param none
 * @return none
 */
static void test_range_full(void) {
  rng_t r = {1};
  int negative = 0;
  for (int i = 0; i < 100; ++i)
    negative += rng_range(&r, INT_MIN, INT_MAX) < 0;
  assert(negative > 20 && negative < 80);
}

int main(void) {
  test_same_seed(), test_diff_seed(), test_golden();
  test_range(), test_range_empty(), test_float();
  test_coin(), test_range_full();
  return 0;
}
