/**
 * @file fsm_test.c
 * @brief Tests for the finite state machine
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

#include "fsm.h"
#include <assert.h>
#include <stddef.h>

// Flag read by the guard.
static bool allowed;

/**
 * @brief Guard that passes when the flag is set
 *
 * @param user unused
 * @return the flag
 */
static bool allow(void *user) {
  (void)user;
  return allowed;
}

/**
 * @brief Init stores the state and empties the table
 *
 * @param none
 * @return none
 */
static void test_init(void) {
  fsm_t f;
  fsm_init(&f, 4, NULL);
  assert(fsm_state(&f) == 4 && f.count == 0);
}

/**
 * @brief A matching row changes the state
 *
 * @param none
 * @return none
 */
static void test_simple(void) {
  fsm_t f;
  fsm_init(&f, 0, NULL);
  fsm_add(&f, 0, 1, 1, NULL);
  assert(fsm_fire(&f, 1) && fsm_state(&f) == 1);
  assert(!fsm_fire(&f, 1));
}

/**
 * @brief A blocked guard prevents the transition
 *
 * @param none
 * @return none
 */
static void test_guard_block(void) {
  fsm_t f;
  allowed = false;
  fsm_init(&f, 0, NULL);
  assert(fsm_add(&f, 0, 5, 1, allow));
  assert(!fsm_fire(&f, 5) && fsm_state(&f) == 0);
}

/**
 * @brief A passing guard lets it through
 *
 * @param none
 * @return none
 */
static void test_guard_pass(void) {
  fsm_t f;
  allowed = true;
  fsm_init(&f, 0, NULL);
  assert(fsm_add(&f, 0, 5, 1, allow));
  assert(fsm_fire(&f, 5) && fsm_state(&f) == 1);
}

/**
 * @brief A from of -1 matches every state
 *
 * @param none
 * @return none
 */
static void test_wildcard(void) {
  fsm_t f;
  fsm_init(&f, 3, NULL);
  fsm_add(&f, -1, 9, 7, NULL);
  assert(fsm_fire(&f, 9) && fsm_state(&f) == 7);
}

/**
 * @brief The first matching row wins
 *
 * @param none
 * @return none
 */
static void test_priority(void) {
  fsm_t f;
  fsm_init(&f, 0, NULL);
  fsm_add(&f, 0, 1, 2, NULL);
  fsm_add(&f, 0, 1, 3, NULL);
  assert(fsm_fire(&f, 1) && fsm_state(&f) == 2);
}

/**
 * @brief Negative ids are refused
 *
 * @param none
 * @return none
 */
static void test_invalid(void) {
  fsm_t f;
  fsm_init(&f, 0, NULL);
  assert(!fsm_add(&f, 0, -1, 1, NULL));
  assert(!fsm_add(&f, 0, 1, -1, NULL));
  assert(!fsm_add(&f, -2, 1, 1, NULL));
}

/**
 * @brief The table stops at capacity
 *
 * @param none
 * @return none
 */
static void test_full(void) {
  fsm_t f;
  fsm_init(&f, 0, NULL);
  for (int i = 0; i < FSM_TRANSITIONS; ++i)
    assert(fsm_add(&f, 0, i, 1, NULL));
  assert(!fsm_add(&f, 0, 99, 1, NULL));
}

int main(void) {
  test_init(), test_simple();
  test_guard_block(), test_guard_pass();
  test_wildcard(), test_priority();
  test_invalid(), test_full();
  return 0;
}
