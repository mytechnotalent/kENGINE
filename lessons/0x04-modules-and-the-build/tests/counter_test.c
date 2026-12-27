/**
 * @file counter_test.c
 * @brief Tests for the counter module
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

#include "counter.h"
#include <assert.h>

/**
 * @brief Reset leaves zero
 *
 * @param none
 * @return none
 */
static void test_reset(void) {
  counter_reset();
  assert(counter_value() == 0);
}

/**
 * @brief Adds accumulate
 *
 * @param none
 * @return none
 */
static void test_add(void) {
  counter_reset();
  counter_add(5);
  counter_add(7);
  assert(counter_value() == 12);
}

/**
 * @brief Negative amounts subtract
 *
 * @param none
 * @return none
 */
static void test_negative(void) {
  counter_reset();
  counter_add(5);
  counter_add(-2);
  assert(counter_value() == 3);
}

/**
 * @brief The state survives between calls
 *
 * @param none
 * @return none
 */
static void test_persistent(void) {
  counter_reset();
  counter_add(1);
  assert(counter_value() == 1);
  assert(counter_value() == 1);
}

int main(void) {
  test_reset();
  test_add();
  test_negative();
  test_persistent();
  return 0;
}
