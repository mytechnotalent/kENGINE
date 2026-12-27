/**
 * @file shot_test.c
 * @brief Tests for camera shots and transitions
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

#include "shot.h"
#include <assert.h>
#include <math.h>

// Tolerance for float comparisons.
#define EPS 0.001f

/**
 * @brief A shot that looks at the origin from z = distance
 *
 * @param z eye distance
 * @param fov field of view
 * @return shot
 */
static shot_t shot_at(float z, float fov) {
  return (shot_t){{0, 1, z}, {0, 0, 0}, fov, 1.0f};
}

/**
 * @brief A new list is empty and idle
 *
 * @param none
 * @return none
 */
static void test_init(void) {
  cut_t c;
  cut_init(&c);
  assert(c.count == 0 && !c.active && c.from == 0 && c.to == 0);
}

/**
 * @brief Shots are added up to capacity
 *
 * @param none
 * @return none
 */
static void test_add(void) {
  cut_t c;
  cut_init(&c);
  for (int i = 0; i < SHOT_MAX; ++i)
    assert(cut_add(&c, shot_at((float)i, 60.0f)));
  assert(!cut_add(&c, shot_at(1, 60.0f)));
}

/**
 * @brief A cut with two shots, played from 0 to 1
 *
 * @param c cut
 * @return none
 */
static void playing(cut_t *c) {
  cut_init(c);
  cut_add(c, shot_at(10, 60.0f)), cut_add(c, shot_at(6, 40.0f));
  cut_play(c, 0, 1);
}

/**
 * @brief Playing validates the indices
 *
 * @param none
 * @return none
 */
static void test_play(void) {
  cut_t c;
  cut_init(&c);
  cut_add(&c, shot_at(10, 60.0f)), cut_add(&c, shot_at(5, 45.0f));
  assert(!cut_play(&c, 0, 0));
  assert(!cut_play(&c, 0, 5));
}

/**
 * @brief Playing a valid pair starts the transition
 *
 * @param none
 * @return none
 */
static void test_play_ok(void) {
  cut_t c;
  cut_init(&c);
  cut_add(&c, shot_at(10, 60.0f)), cut_add(&c, shot_at(5, 45.0f));
  assert(cut_play(&c, 0, 1));
  assert(c.active && c.from == 0 && c.to == 1 && c.time == 0.0f);
}

/**
 * @brief Updating advances the transition
 *
 * @param none
 * @return none
 */
static void test_update(void) {
  cut_t c;
  playing(&c);
  cut_update(&c, 0.5f);
  assert(c.active);
}

/**
 * @brief Updating past the duration finishes it
 *
 * @param none
 * @return none
 */
static void test_update_ends(void) {
  cut_t c;
  playing(&c);
  cut_update(&c, 1.1f);
  assert(!c.active && c.from == 1 && c.to == 1);
}

/**
 * @brief Sampling before playing returns the first shot
 *
 * @param none
 * @return none
 */
static void test_sample(void) {
  cut_t c;
  cut_init(&c);
  cut_add(&c, shot_at(10, 60.0f)), cut_add(&c, shot_at(6, 40.0f));
  assert(fabsf(cut_sample(&c).pos.z - 10.0f) < EPS);
}

/**
 * @brief Sampling mid-transition interpolates
 *
 * @param none
 * @return none
 */
static void test_sample_mid(void) {
  cut_t c;
  playing(&c);
  cut_update(&c, 0.5f);
  shot_t mid = cut_sample(&c);
  assert(fabsf(mid.pos.z - 8.0f) < EPS && fabsf(mid.fov - 50.0f) < EPS);
}

/**
 * @brief Sampling after the end reaches the second shot
 *
 * @param none
 * @return none
 */
static void test_sample_end(void) {
  cut_t c;
  playing(&c);
  cut_update(&c, 1.1f);
  assert(fabsf(cut_sample(&c).pos.z - 6.0f) < EPS);
}

/**
 * @brief Easing is symmetric and slow at the start
 *
 * @param none
 * @return none
 */
static void test_ease(void) {
  assert(ease_in_out(0.0f) == 0.0f && ease_in_out(1.0f) == 1.0f);
  assert(fabsf(ease_in_out(0.5f) - 0.5f) < EPS);
  assert(ease_in_out(0.25f) < 0.25f);
  assert(ease_in_out(-1.0f) == 0.0f && ease_in_out(2.0f) == 1.0f);
}

/**
 * @brief A second move during a blend continues from the current view
 *
 * @param none
 * @return none
 */
static void test_redirect(void) {
  cut_t c;
  playing(&c);
  cut_update(&c, 0.5f);
  assert(cut_to(&c, 0));
  assert(fabsf(cut_sample(&c).pos.z - 8.0f) < EPS);
  cut_update(&c, 1.1f), assert(fabsf(cut_sample(&c).pos.z - 10.0f) < EPS);
}

/**
 * @brief Moving to the resting shot or a bad index is refused
 *
 * @param none
 * @return none
 */
static void test_redirect_bad(void) {
  cut_t c;
  playing(&c);
  assert(!cut_to(&c, 2) && !cut_to(&c, -1));
  cut_update(&c, 1.1f);
  assert(!cut_to(&c, 1) && cut_to(&c, 0));
}

int main(void) {
  test_redirect(), test_redirect_bad();
  test_init(), test_add(), test_play(), test_play_ok();
  test_update(), test_update_ends();
  test_sample(), test_sample_mid(), test_sample_end();
  test_ease();
  return 0;
}
