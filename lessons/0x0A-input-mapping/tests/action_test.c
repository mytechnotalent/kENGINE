/**
 * @file action_test.c
 * @brief Tests for named actions and bindings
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

#include "action.h"
#include "raylib.h"
#include <assert.h>
#include <string.h>

/**
 * @brief Defaults are WASD in order
 *
 * @param none
 * @return none
 */
static void test_defaults(void) {
  action_reset();
  assert(action_key(ACTION_UP) == KEY_W);
  assert(action_key(ACTION_DOWN) == KEY_S);
  assert(action_key(ACTION_LEFT) == KEY_A);
  assert(action_key(ACTION_RIGHT) == KEY_D);
}

/**
 * @brief Rebind one action and leave the others alone
 *
 * @param none
 * @return none
 */
static void test_bind(void) {
  action_reset();
  action_bind(ACTION_UP, KEY_I);
  assert(action_key(ACTION_UP) == KEY_I);
  assert(action_key(ACTION_DOWN) == KEY_S);
}

/**
 * @brief An out-of-range action is ignored and rejected
 *
 * @param none
 * @return none
 */
static void test_invalid(void) {
  action_reset();
  action_bind((action_t)99, KEY_I);
  assert(action_key((action_t)99) == -1);
  assert(action_key((action_t)-1) == -1);
  assert(strcmp(action_label((action_t)99), "?") == 0);
}

/**
 * @brief Reset restores every default
 *
 * @param none
 * @return none
 */
static void test_reset(void) {
  action_bind(ACTION_UP, KEY_I);
  action_bind(ACTION_RIGHT, KEY_L);
  action_reset();
  assert(action_key(ACTION_UP) == KEY_W);
  assert(action_key(ACTION_RIGHT) == KEY_D);
}

/**
 * @brief Labels are short names, one per action
 *
 * @param none
 * @return none
 */
static void test_labels(void) {
  assert(strcmp(action_label(ACTION_UP), "up") == 0);
  assert(strcmp(action_label(ACTION_RIGHT), "right") == 0);
}

/**
 * @brief Every bound key has text to show, even without a system name
 *
 * @param none
 * @return none
 */
static void test_key_text(void) {
  assert(strcmp(action_key_text(KEY_I, "i"), "i") == 0);
  assert(strcmp(action_key_text(KEY_SPACE, NULL), "space") == 0);
  assert(strcmp(action_key_text(KEY_I, NULL), "?") == 0);
}

int main(void) {
  test_defaults(), test_bind(), test_invalid();
  test_reset(), test_labels(), test_key_text();
  return 0;
}
