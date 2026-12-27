/**
 * @file anim_test.c
 * @brief Tests for animation tags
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

#include "anim.h"
#include "sheet.h"
#include <assert.h>
#include <stddef.h>

/**
 * @brief Build a test sheet
 *
 * @param s sheet
 * @return none
 */
static void setup_sheet(sheet_t *s) {
  sheet_init(s, 32, 32, 4, 8);
  sheet_add_tag(s, "idle", 0, 4, 8.0f, true);
}

/**
 * @brief Build and start an anim
 *
 * @param a anim
 * @param s sheet
 * @return none
 */
static void setup_anim(anim_t *a, sheet_t *s) {
  anim_init(a, s, 0);
  anim_play(a);
}

/**
 * @brief A fresh anim is stopped
 *
 * @param none
 * @return none
 */
static void test_init(void) {
  sheet_t s;
  setup_sheet(&s);
  anim_t a;
  anim_init(&a, &s, 0);
  assert(!anim_playing(&a) && anim_frame(&a) == 0);
}

/**
 * @brief Play sets the flag
 *
 * @param none
 * @return none
 */

/**
 * @brief Play sets the flag
 *
 * @param none
 * @return none
 */
static void test_play(void) {
  sheet_t s;
  setup_sheet(&s);
  anim_t a;
  setup_anim(&a, &s);
  assert(anim_playing(&a));
}

/**
 * @brief Stop clears the flag
 *
 * @param none
 * @return none
 */
static void test_stop(void) {
  sheet_t s;
  setup_sheet(&s);
  anim_t a;
  setup_anim(&a, &s);
  anim_stop(&a);
  assert(!anim_playing(&a));
}

/**
 * @brief Time advances the frame
 *
 * @param none
 * @return none
 */
static void test_advance(void) {
  sheet_t s;
  setup_sheet(&s);
  anim_t a;
  setup_anim(&a, &s);
  anim_update(&a, 0.2f);
  assert(anim_frame(&a) > 0);
}

/**
 * @brief A null sheet returns frame zero
 *
 * @param none
 * @return none
 */
static void test_null(void) {
  anim_t a;
  anim_init(&a, NULL, 0);
  assert(anim_frame(&a) == 0);
}

/**
 * @brief Build a sheet with a looping tag and a one-shot tag
 *
 * @param s sheet
 * @return none
 */
static void setup_two(sheet_t *s) {
  sheet_init(s, 32, 32, 4, 8);
  sheet_add_tag(s, "walk", 0, 4, 8.0f, true);
  sheet_add_tag(s, "hurt", 4, 4, 8.0f, false);
}

/**
 * @brief The length of a tag is its frame count divided by its speed
 *
 * @param none
 * @return none
 */
static void test_length(void) {
  sheet_t s;
  setup_two(&s);
  assert(anim_length(&s, 0) > 0.49f && anim_length(&s, 0) < 0.51f);
}

/**
 * @brief A one-shot tag stops by itself on its last frame
 *
 * @param none
 * @return none
 */
static void test_one_shot(void) {
  sheet_t s;
  setup_two(&s);
  anim_t a = {&s, 1, 0.0f, true};
  anim_update(&a, 5.0f);
  assert(!anim_playing(&a) && anim_frame(&a) == 7);
}

/**
 * @brief A looping tag keeps playing and starts over
 *
 * @param none
 * @return none
 */
static void test_loop(void) {
  sheet_t s;
  setup_two(&s);
  anim_t a;
  setup_anim(&a, &s);
  anim_update(&a, 0.55f);
  assert(anim_playing(&a) && anim_frame(&a) == 0);
}

/**
 * @brief The time of a looping tag never grows past the tag
 *
 * @param none
 * @return none
 */
static void test_time_wraps(void) {
  sheet_t s;
  setup_two(&s);
  anim_t a = {&s, 0, 0.0f, true};
  for (int i = 0; i < 100; ++i)
    anim_update(&a, 0.3f);
  assert(a.time < 0.5f);
}

int main(void) {
  test_init(), test_play();
  test_stop(), test_advance();
  test_null(), test_length();
  test_one_shot(), test_loop();
  test_time_wraps();
  return 0;
}
