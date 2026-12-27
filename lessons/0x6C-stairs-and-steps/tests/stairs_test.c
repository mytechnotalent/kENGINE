/**
 * @file stairs_test.c
 * @brief Tests for stair sequences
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

#include "stairs.h"
#include <assert.h>
#include <math.h>

// Tolerance for float comparisons.
#define EPS 0.001f

/**
 * @brief Building fills heights from first and rise
 *
 * @param none
 * @return none
 */
static void test_build(void) {
  stairs_t s;
  assert(stairs_build(&s, 4, 0.0f, 1.0f));
  assert(s.count == 4 && fabsf(s.heights[3] - 3.0f) < EPS);
  assert(fabsf(stairs_total(&s) - 3.0f) < EPS);
}

/**
 * @brief A negative rise descends and the count caps
 *
 * @param none
 * @return none
 */
static void test_descend(void) {
  stairs_t s;
  assert(stairs_build(&s, 100, 5.0f, -0.5f));
  assert(s.count == STAIR_MAX && s.heights[1] == 4.5f);
  assert(stairs_total(&s) < 0.0f);
}

/**
 * @brief A non-positive step count is refused
 *
 * @param none
 * @return none
 */
static void test_invalid(void) {
  stairs_t s;
  assert(!stairs_build(&s, 0, 0.0f, 1.0f));
}

/**
 * @brief Index finds the step under a height
 *
 * @param none
 * @return none
 */
static void test_index(void) {
  stairs_t s;
  stairs_build(&s, 4, 0.0f, 1.0f);
  assert(stairs_index(&s, -1.0f) == 0);
  assert(stairs_index(&s, 1.5f) == 1);
  assert(stairs_index(&s, 99.0f) == 3);
}

/**
 * @brief Index on an empty staircase is invalid
 *
 * @param none
 * @return none
 */
static void test_index_empty(void) {
  stairs_t e = {0};
  assert(stairs_index(&e, 1.0f) == -1);
}

/**
 * @brief Climbability compares each gap with the limit
 *
 * @param none
 * @return none
 */
static void test_climbable(void) {
  stairs_t s;
  stairs_build(&s, 4, 0.0f, 1.0f);
  assert(!stairs_climbable(&s, 0.6f));
  assert(stairs_climbable(&s, 1.2f));
}

/**
 * @brief A rise of exactly the limit is climbable on every step
 *
 * @param none
 * @return none
 */
static void test_exact_limit(void) {
  stairs_t s;
  stairs_build(&s, STAIR_MAX, 0.0f, 1.2f);
  assert(stairs_climbable(&s, 1.2f));
  stairs_build(&s, STAIR_MAX, 0.0f, 1.3f);
  assert(!stairs_climbable(&s, 1.2f));
}

/**
 * @brief Rises are limited and drops are not
 *
 * @param none
 * @return none
 */
static void test_can_step(void) {
  assert(stairs_can_step(0.0f, 1.2f, 1.2f));
  assert(!stairs_can_step(0.0f, 1.3f, 1.2f));
  assert(stairs_can_step(6.0f, 0.0f, 1.2f));
}

int main(void) {
  test_build(), test_descend();
  test_invalid(), test_index(), test_index_empty(), test_climbable();
  test_exact_limit(), test_can_step();
  return 0;
}
