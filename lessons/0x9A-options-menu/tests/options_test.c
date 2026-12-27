/**
 * @file options_test.c
 * @brief Tests for game options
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

#include "options.h"
#include <assert.h>

/**
 * @brief Defaults are set
 *
 * @param none
 * @return none
 */
static void test_init(void) {
  options_t o;
  options_init(&o);
  assert(options_volume(&o) == 1.0f);
  assert(options_sensitivity(&o) == 1.0f);
  assert(options_difficulty(&o) == 1);
  assert(!options_fullscreen(&o));
}

/**
 * @brief Volume clamps to the range
 *
 * @param none
 * @return none
 */
static void test_volume(void) {
  options_t o;
  options_init(&o);
  options_set_volume(&o, 2.0f);
  assert(options_volume(&o) == 1.0f);
  options_set_volume(&o, -1.0f);
  assert(options_volume(&o) == 0.0f);
}

/**
 * @brief Sensitivity clamps to the range
 *
 * @param none
 * @return none
 */
static void test_sensitivity(void) {
  options_t o;
  options_init(&o);
  options_set_sensitivity(&o, 3.0f);
  assert(options_sensitivity(&o) == 2.0f);
  options_set_sensitivity(&o, -1.0f);
  assert(options_sensitivity(&o) == 0.0f);
}

/**
 * @brief Difficulty clamps to the range
 *
 * @param none
 * @return none
 */
static void test_difficulty(void) {
  options_t o;
  options_init(&o);
  options_set_difficulty(&o, 9);
  assert(options_difficulty(&o) == 2);
  options_set_difficulty(&o, -1);
  assert(options_difficulty(&o) == 0);
}

/**
 * @brief Fullscreen toggles
 *
 * @param none
 * @return none
 */
static void test_fullscreen(void) {
  options_t o;
  options_init(&o);
  options_toggle_fullscreen(&o);
  assert(options_fullscreen(&o));
  options_toggle_fullscreen(&o);
  assert(!options_fullscreen(&o));
}

/**
 * @brief After Hard comes Easy, so every level can be reached
 *
 * @param none
 * @return none
 */
static void test_next_difficulty(void) {
  options_t o;
  options_init(&o);
  options_next_difficulty(&o);
  assert(options_difficulty(&o) == 2);
  options_next_difficulty(&o);
  assert(options_difficulty(&o) == 0);
}

int main(void) {
  test_init(), test_volume(), test_sensitivity();
  test_difficulty(), test_next_difficulty(), test_fullscreen();
  return 0;
}
