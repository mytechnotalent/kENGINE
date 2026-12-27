/**
 * @file triggers_test.c
 * @brief Tests for the trigger table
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

#include "triggers.h"
#include <assert.h>

// Action output buffer.
static int actions[TRIGGER_MAX];

/**
 * @brief A new table is empty and validates its rows
 *
 * @param none
 * @return none
 */
static void test_add(void) {
  triggers_t t;
  triggers_init(&t);
  assert(t.count == 0);
  assert(triggers_add(&t, (trigger_t){TRIGGER_USE, 1, 0, false, false}));
  assert(!triggers_add(&t, (trigger_t){TRIGGER_USE, -1, 0, false, false}));
  assert(!triggers_add(&t, (trigger_t){TRIGGER_USE, 1, -1, false, false}));
}

/**
 * @brief Only the matching kind and tag fire
 *
 * @param none
 * @return none
 */
static void test_match(void) {
  triggers_t t;
  triggers_init(&t);
  triggers_add(&t, (trigger_t){TRIGGER_WALK, 1, 0, false, false});
  triggers_add(&t, (trigger_t){TRIGGER_USE, 1, 1, false, false});
  assert(triggers_fire(&t, TRIGGER_USE, 1, actions, TRIGGER_MAX) == 1);
  assert(actions[0] == 1);
}

/**
 * @brief A wrong tag fires nothing
 *
 * @param none
 * @return none
 */
static void test_no_match(void) {
  triggers_t t;
  triggers_init(&t);
  triggers_add(&t, (trigger_t){TRIGGER_USE, 1, 1, false, false});
  assert(triggers_fire(&t, TRIGGER_USE, 2, actions, TRIGGER_MAX) == 0);
}

/**
 * @brief A walk trigger paired with a repeatable and a once row
 *
 * @param t triggers
 * @return none
 */
static void walk_pair(triggers_t *t) {
  triggers_init(t);
  triggers_add(t, (trigger_t){TRIGGER_WALK, 1, 0, false, false});
  triggers_add(t, (trigger_t){TRIGGER_WALK, 1, 1, true, false});
}

/**
 * @brief Repeatable and once rows both fire the first time
 *
 * @param none
 * @return none
 */
static void test_once(void) {
  triggers_t t;
  walk_pair(&t);
  assert(triggers_fire(&t, TRIGGER_WALK, 1, actions, TRIGGER_MAX) == 2);
}

/**
 * @brief Only the repeatable row fires the second time
 *
 * @param none
 * @return none
 */
static void test_once_second(void) {
  triggers_t t;
  walk_pair(&t);
  triggers_fire(&t, TRIGGER_WALK, 1, actions, TRIGGER_MAX);
  assert(triggers_fire(&t, TRIGGER_WALK, 1, actions, TRIGGER_MAX) == 1);
  assert(actions[0] == 0);
}

/**
 * @brief The action buffer is respected
 *
 * @param none
 * @return none
 */
static void test_cap(void) {
  triggers_t t;
  triggers_init(&t);
  triggers_add(&t, (trigger_t){TRIGGER_USE, 1, 0, false, false});
  triggers_add(&t, (trigger_t){TRIGGER_USE, 1, 1, false, false});
  assert(triggers_fire(&t, TRIGGER_USE, 1, actions, 1) == 1);
}

/**
 * @brief Entering fires once, and again after leaving the area
 *
 * @param none
 * @return none
 */
static void test_enter(void) {
  int last = 0;
  assert(triggers_enter(&last, 1) && !triggers_enter(&last, 1));
  assert(triggers_enter(&last, 2));
  assert(!triggers_enter(&last, 0) && last == 0);
  assert(triggers_enter(&last, 2));
}

int main(void) {
  test_add(), test_match(), test_no_match();
  test_once(), test_once_second(), test_cap();
  test_enter();
  return 0;
}
