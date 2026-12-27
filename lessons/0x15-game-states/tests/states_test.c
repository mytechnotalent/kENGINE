/**
 * @file states_test.c
 * @brief Tests for the state stack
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

#include "states.h"
#include <assert.h>

/**
 * @brief An empty stack has no top
 *
 * @param none
 * @return none
 */
static void test_init(void) {
  state_stack_t s;
  states_init(&s);
  assert(states_depth(&s) == 0);
  assert(states_top(&s) == -1);
}

/**
 * @brief A pushed state becomes the top
 *
 * @param none
 * @return none
 */
static void test_push(void) {
  state_stack_t s;
  states_init(&s);
  assert(states_push(&s, STATE_PLAY));
  assert(states_depth(&s) == 1);
  assert(states_top(&s) == STATE_PLAY);
}

/**
 * @brief Pops expose the previous state, last in first out
 *
 * @param none
 * @return none
 */
static void test_lifo(void) {
  state_stack_t s;
  states_init(&s), states_push(&s, STATE_TITLE);
  states_push(&s, STATE_PLAY);
  states_push(&s, STATE_PAUSE);
  assert(states_top(&s) == STATE_PAUSE);
  assert(states_pop(&s) && states_top(&s) == STATE_PLAY);
}

/**
 * @brief Popping an empty stack reports failure
 *
 * @param none
 * @return none
 */
static void test_pop_empty(void) {
  state_stack_t s;
  states_init(&s);
  assert(!states_pop(&s));
}

/**
 * @brief Out-of-range states are refused
 *
 * @param none
 * @return none
 */
static void test_invalid(void) {
  state_stack_t s;
  states_init(&s);
  assert(!states_push(&s, STATE_COUNT));
  assert(!states_push(&s, (state_id_t)-1));
}

/**
 * @brief The stack stops at its capacity
 *
 * @param none
 * @return none
 */
static void test_capacity(void) {
  state_stack_t s;
  states_init(&s);
  for (int i = 0; i < STATES_MAX; ++i)
    assert(states_push(&s, STATE_PLAY));
  assert(!states_push(&s, STATE_PLAY));
}

/**
 * @brief A pushed state is reported for entry exactly once
 *
 * @param none
 * @return none
 */
static void test_entered_once(void) {
  state_stack_t s;
  states_init(&s);
  assert(states_entered(&s) == -1);
  states_push(&s, STATE_TITLE);
  assert(states_entered(&s) == STATE_TITLE);
  assert(states_entered(&s) == -1);
}

/**
 * @brief Resuming from pause does not enter the play state again
 *
 * @param none
 * @return none
 */
static void test_resume(void) {
  state_stack_t s;
  states_init(&s), states_push(&s, STATE_PLAY);
  assert(states_entered(&s) == STATE_PLAY);
  assert(states_push(&s, STATE_PAUSE) && states_entered(&s) == STATE_PAUSE);
  assert(states_pop(&s) && states_top(&s) == STATE_PLAY);
  assert(states_entered(&s) == -1);
}

int main(void) {
  test_init(), test_push(), test_lifo();
  test_pop_empty(), test_invalid(), test_capacity();
  test_entered_once(), test_resume();
  return 0;
}
