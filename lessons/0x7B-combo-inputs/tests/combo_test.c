/**
 * @file combo_test.c
 * @brief Tests for combo input matching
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

#include "combo.h"
#include <assert.h>

// Two definitions: 1,2 and 2,3.
static const combo_def_t DEFS[] = {{{1, 2}, 2, "ab"}, {{2, 3}, 2, "bc"}};

/**
 * @brief A new history is empty
 *
 * @param none
 * @return none
 */
static void test_init(void) {
  combo_state_t s;
  combo_init(&s);
  assert(s.count == 0 && combo_match(DEFS, 2, &s) == -1);
}

/**
 * @brief Overflow drops the oldest press
 *
 * @param none
 * @return none
 */
static void test_overflow(void) {
  combo_state_t s;
  combo_init(&s);
  for (int i = 1; i <= 5; ++i)
    combo_push(&s, i);
  assert(s.count == COMBO_LEN && s.history[0] == 2 && s.history[3] == 5);
}

/**
 * @brief Presses expire after the window
 *
 * @param none
 * @return none
 */
static void test_age(void) {
  combo_state_t s;
  combo_init(&s);
  combo_push(&s, 1);
  combo_age(&s, COMBO_WINDOW - 0.01f);
  assert(s.count == 1);
}

/**
 * @brief A press older than the window is dropped
 *
 * @param none
 * @return none
 */
static void test_age_expires(void) {
  combo_state_t s;
  combo_init(&s);
  combo_push(&s, 1);
  combo_age(&s, COMBO_WINDOW + 0.01f);
  assert(s.count == 0);
}

/**
 * @brief Matching is on the newest suffix
 *
 * @param none
 * @return none
 */
static void test_match(void) {
  combo_state_t s;
  combo_init(&s);
  combo_push(&s, 1), combo_push(&s, 2);
  assert(combo_match(DEFS, 2, &s) == 0);
  combo_push(&s, 3);
  assert(combo_match(DEFS, 2, &s) == 1);
}

// The same two combos in both orders.
static const combo_def_t LONG_FIRST[] = {{{1, 1, 1}, 3, "triple"},
                                         {{1, 1}, 2, "double"}};
static const combo_def_t SHORT_FIRST[] = {{{1, 1}, 2, "double"},
                                          {{1, 1, 1}, 3, "triple"}};

/**
 * @brief When two definitions match, the first in the table wins
 *
 * @param none
 * @return none
 */
static void test_priority(void) {
  combo_state_t s;
  combo_init(&s), combo_push(&s, 1), combo_push(&s, 1);
  assert(combo_match(LONG_FIRST, 2, &s) == 1);
  combo_push(&s, 1);
  assert(combo_match(LONG_FIRST, 2, &s) == 0);
  assert(combo_match(SHORT_FIRST, 2, &s) == 0);
}

/**
 * @brief The window limits each pause, not the whole combo
 *
 * @param none
 * @return none
 */
static void test_slow_combo(void) {
  static const combo_def_t TRIPLE[] = {{{1, 1, 1}, 3, "triple"}};
  combo_state_t s;
  combo_init(&s);
  for (int i = 0; i < 3; ++i)
    combo_age(&s, 0.25f), combo_push(&s, 1);
  assert(combo_match(TRIPLE, 1, &s) == 0);
}

/**
 * @brief An expired first press breaks an old combo
 *
 * @param none
 * @return none
 */
static void test_expiry(void) {
  combo_state_t s;
  combo_init(&s);
  combo_push(&s, 1);
  combo_age(&s, COMBO_WINDOW + 0.1f);
  combo_push(&s, 2);
  assert(combo_match(DEFS, 2, &s) == -1);
}

int main(void) {
  test_init(), test_overflow();
  test_age(), test_age_expires(), test_match();
  test_priority(), test_slow_combo(), test_expiry();
  return 0;
}
