/**
 * @file testkit_test.c
 * @brief Tests for the tiny test framework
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

#include "testkit.h"
#include <assert.h>
#include <stddef.h>

/**
 * @brief A case with two passing checks
 *
 * @param none
 * @return none
 */
static void passing(void) {
  tk_check(1 + 1 == 2, "math works");
  tk_check(true, "true is true");
}

/**
 * @brief A case with one failing check, used to test failure counting
 *
 * @param none
 * @return none
 */
static void failing(void) { tk_check(false, "deliberate failure"); }

/**
 * @brief A new suite has zero counters
 *
 * @param none
 * @return none
 */
static void test_init(void) {
  tk_t t;
  tk_init(&t);
  assert(t.count == 0 && t.checks == 0 && t.failures == 0);
}

/**
 * @brief A passing suite reports no failures
 *
 * @param none
 * @return none
 */
static void test_pass(void) {
  tk_t t;
  tk_init(&t);
  tk_add(&t, "pass", passing);
  assert(tk_run(&t) == 0);
  assert(t.checks == 2 && t.failures == 0);
}

/**
 * @brief A failing suite reports one failure (the FAIL line is expected)
 *
 * @param none
 * @return none
 */
static void test_fail(void) {
  tk_t t;
  tk_init(&t);
  tk_add(&t, "fail", failing);
  assert(tk_run(&t) == 1);
  assert(t.failures == 1);
}

/**
 * @brief Checks outside a run are ignored
 *
 * @param none
 * @return none
 */
static void test_outside(void) {
  tk_t t;
  tk_init(&t);
  tk_check(false, "ignored");
  assert(t.checks == 0 && t.failures == 0);
}

/**
 * @brief Registration stops at capacity
 *
 * @param none
 * @return none
 */
static void test_full(void) {
  tk_t t;
  tk_init(&t);
  for (int i = 0; i < TK_TESTS; ++i)
    assert(tk_add(&t, "x", passing));
  assert(!tk_add(&t, "y", passing));
}

/**
 * @brief NULL names and bodies are refused
 *
 * @param none
 * @return none
 */
static void test_null(void) {
  tk_t t;
  tk_init(&t);
  assert(!tk_add(&t, NULL, passing));
  assert(!tk_add(&t, "x", NULL));
}

int main(void) {
  test_init(), test_pass();
  test_fail(), test_outside();
  test_full(), test_null();
  return 0;
}
