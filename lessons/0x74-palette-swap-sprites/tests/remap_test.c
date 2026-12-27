/**
 * @file remap_test.c
 * @brief Tests for index remap tables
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

#include "remap.h"
#include <assert.h>

/**
 * @brief Identity maps every index to itself and caps
 *
 * @param none
 * @return none
 */
static void test_identity(void) {
  remap_t r;
  remap_identity(&r, 8);
  assert(r.count == 8 && remap_get(&r, 3) == 3);
  remap_identity(&r, 99);
  assert(r.count == REMAP_MAX);
}

/**
 * @brief Out-of-range indices pass through
 *
 * @param none
 * @return none
 */
static void test_bounds(void) {
  remap_t r;
  remap_identity(&r, 4);
  assert(remap_get(&r, -1) == -1 && remap_get(&r, 9) == 9);
}

/**
 * @brief Setting validates both ends
 *
 * @param none
 * @return none
 */
static void test_set(void) {
  remap_t r;
  remap_identity(&r, 4);
  assert(remap_set(&r, 1, 3) && remap_get(&r, 1) == 3);
  assert(!remap_set(&r, 1, 9) && !remap_set(&r, -1, 0));
}

/**
 * @brief Swap exchanges and undoes itself
 *
 * @param none
 * @return none
 */
static void test_swap(void) {
  remap_t r;
  remap_identity(&r, 4);
  remap_swap(&r, 0, 2);
  assert(remap_get(&r, 0) == 2 && remap_get(&r, 2) == 0);
  remap_swap(&r, 0, 2);
  assert(remap_get(&r, 0) == 0);
}

/**
 * @brief Rotate shifts a range left and wraps
 *
 * @param none
 * @return none
 */
static void test_rotate(void) {
  remap_t r;
  remap_identity(&r, 6);
  remap_rotate(&r, 1, 3);
  assert(remap_get(&r, 1) == 2 && remap_get(&r, 3) == 1);
  assert(remap_get(&r, 0) == 0 && remap_get(&r, 4) == 4);
}

int main(void) {
  test_identity(), test_bounds();
  test_set(), test_swap(), test_rotate();
  return 0;
}
