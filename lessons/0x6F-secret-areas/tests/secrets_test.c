/**
 * @file secrets_test.c
 * @brief Tests for secret tracking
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

#include "secrets.h"
#include <assert.h>
#include <math.h>

// Tolerance for float comparisons.
#define EPS 0.001f

/**
 * @brief A new tracker is empty
 *
 * @param none
 * @return none
 */
static void test_init(void) {
  secrets_t s;
  secrets_init(&s);
  assert(s.total == 0 && s.hits == 0 && secrets_fraction(&s) == 0.0f);
}

/**
 * @brief Marking counts each valid id once
 *
 * @param none
 * @return none
 */
static void test_mark(void) {
  secrets_t s;
  secrets_init(&s);
  assert(secrets_mark(&s, 1));
  assert(!secrets_mark(&s, 1));
  assert(!secrets_mark(&s, 0) && !secrets_mark(&s, SECRET_MAX));
  assert(s.total == 1);
}

/**
 * @brief Entering counts only the first time and only marked ids
 *
 * @param none
 * @return none
 */
static void test_enter(void) {
  secrets_t s;
  secrets_init(&s);
  assert(!secrets_enter(&s, 1));
  secrets_mark(&s, 1);
  assert(secrets_enter(&s, 1));
}

/**
 * @brief A secret counts once
 *
 * @param none
 * @return none
 */
static void test_enter_once(void) {
  secrets_t s;
  secrets_init(&s);
  secrets_mark(&s, 1);
  secrets_enter(&s, 1);
  assert(!secrets_enter(&s, 1));
  assert(s.hits == 1);
}

/**
 * @brief The fraction is found over total
 *
 * @param none
 * @return none
 */
static void test_fraction(void) {
  secrets_t s;
  secrets_init(&s);
  secrets_mark(&s, 1), secrets_mark(&s, 2);
  secrets_enter(&s, 1);
  assert(fabsf(secrets_fraction(&s) - 0.5f) < EPS);
}

/**
 * @brief Finding every secret is a full fraction
 *
 * @param none
 * @return none
 */
static void test_fraction_done(void) {
  secrets_t s;
  secrets_init(&s);
  secrets_mark(&s, 1), secrets_mark(&s, 2);
  secrets_enter(&s, 1), secrets_enter(&s, 2);
  assert(fabsf(secrets_fraction(&s) - 1.0f) < EPS);
}

int main(void) {
  test_init();
  test_mark(), test_enter(), test_enter_once();
  test_fraction(), test_fraction_done();
  return 0;
}
