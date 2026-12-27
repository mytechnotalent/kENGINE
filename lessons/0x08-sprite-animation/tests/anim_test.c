/**
 * @file anim_test.c
 * @brief Tests for the looping frame animation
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

#include "anim.h"
#include <assert.h>

// Frame count and frame time used by most cases.
#define TEST_FRAMES 4
#define TEST_TIME 0.1f

/**
 * @brief Start resets the animation
 *
 * @param none
 * @return none
 */
static void test_start(void) {
  anim_t a = {2, 9, 9.0f, 9.0f};
  anim_start(&a, TEST_FRAMES, TEST_TIME);
  assert(a.frame == 0);
  assert(a.frame_count == TEST_FRAMES);
  assert(a.frame_time == TEST_TIME);
  assert(a.timer == 0.0f);
}

/**
 * @brief Half a frame does not advance, a full one does
 *
 * @param none
 * @return none
 */
static void test_tick(void) {
  anim_t a;
  anim_start(&a, TEST_FRAMES, TEST_TIME);
  anim_update(&a, TEST_TIME / 2.0f);
  assert(a.frame == 0);
  anim_update(&a, TEST_TIME / 2.0f);
  assert(a.frame == 1);
}

/**
 * @brief A large dt advances several frames at once
 *
 * @param none
 * @return none
 */
static void test_catch_up(void) {
  anim_t a;
  anim_start(&a, TEST_FRAMES, TEST_TIME);
  anim_update(&a, TEST_TIME * 2.5f);
  assert(a.frame == 2);
  assert(a.timer > 0.0f && a.timer < TEST_TIME);
}

/**
 * @brief The cycle wraps back to frame 0
 *
 * @param none
 * @return none
 */
static void test_wrap(void) {
  anim_t a;
  anim_start(&a, TEST_FRAMES, TEST_TIME);
  anim_update(&a, TEST_TIME * TEST_FRAMES);
  assert(a.frame == 0);
}

/**
 * @brief Non-positive dt is ignored, bad setup is clamped
 *
 * @param none
 * @return none
 */
static void test_guards(void) {
  anim_t a;
  anim_start(&a, 0, 0.0f);
  assert(a.frame_count == 1);
  assert(a.frame_time == 1.0f);
  anim_update(&a, -1.0f);
  assert(a.frame == 0);
}

int main(void) {
  test_start();
  test_tick();
  test_catch_up();
  test_wrap();
  test_guards();
  return 0;
}
