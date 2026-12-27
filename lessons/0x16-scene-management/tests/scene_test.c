/**
 * @file scene_test.c
 * @brief Tests for the deferred scene switcher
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

#include "scene.h"
#include <assert.h>

/**
 * @brief The game starts on the menu with nothing pending
 *
 * @param none
 * @return none
 */
static void test_init(void) {
  scene_state_t s;
  scene_init(&s);
  assert(scene_current(&s) == SCENE_MENU);
  assert(scene_pending(&s) == SCENE_COUNT);
}

/**
 * @brief A request does not change the scene until it is applied
 *
 * @param none
 * @return none
 */
static void test_request(void) {
  scene_state_t s;
  scene_init(&s);
  scene_request(&s, SCENE_LEVEL1);
  assert(scene_pending(&s) == SCENE_LEVEL1 && scene_current(&s) == SCENE_MENU);
  assert(scene_apply(&s) && scene_current(&s) == SCENE_LEVEL1);
  assert(scene_pending(&s) == SCENE_COUNT);
}

/**
 * @brief The last request wins
 *
 * @param none
 * @return none
 */
static void test_last_wins(void) {
  scene_state_t s;
  scene_init(&s);
  scene_request(&s, SCENE_LEVEL1);
  scene_request(&s, SCENE_LEVEL2);
  assert(scene_apply(&s));
  assert(scene_current(&s) == SCENE_LEVEL2);
}

/**
 * @brief Requesting the current scene changes nothing
 *
 * @param none
 * @return none
 */
static void test_same(void) {
  scene_state_t s;
  scene_init(&s);
  scene_request(&s, SCENE_MENU);
  assert(!scene_apply(&s));
  assert(scene_current(&s) == SCENE_MENU);
}

/**
 * @brief Invalid ids are ignored
 *
 * @param none
 * @return none
 */
static void test_invalid(void) {
  scene_state_t s;
  scene_init(&s);
  scene_request(&s, SCENE_COUNT);
  scene_request(&s, (scene_id_t)-1);
  assert(scene_pending(&s) == SCENE_COUNT);
}

/**
 * @brief Applying with nothing pending reports no change
 *
 * @param none
 * @return none
 */
static void test_none(void) {
  scene_state_t s;
  scene_init(&s);
  assert(!scene_apply(&s));
}

int main(void) {
  test_init(), test_request(), test_last_wins();
  test_same(), test_invalid(), test_none();
  return 0;
}
