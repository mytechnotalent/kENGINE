/**
 * @file bob_test.c
 * @brief Tests for the weapon view bob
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

#include "bob.h"
#include <assert.h>
#include <math.h>

// Tolerance for float comparisons.
#define EPS 0.001f

/**
 * @brief A new bob is at rest with no sway
 *
 * @param none
 * @return none
 */
static void test_init(void) {
  bob_t b;
  bob_init(&b);
  assert(b.phase == 0.0f && b.amount == 0.0f);
  Vector2 o = bob_offset(&b);
  assert(o.x == 0.0f && o.y == 0.0f);
}

/**
 * @brief The phase depends on distance, not on the frame size
 *
 * @param none
 * @return none
 */
static void test_phase_by_distance(void) {
  bob_t a, b;
  bob_init(&a), bob_init(&b);
  bob_update(&a, 50.0f, 0.1f), bob_update(&a, 50.0f, 0.1f);
  bob_update(&b, 50.0f, 0.2f);
  assert(fabsf(a.phase - b.phase) < EPS);
}

/**
 * @brief Zero speed leaves the cycle untouched
 *
 * @param none
 * @return none
 */
static void test_zero_speed(void) {
  bob_t b;
  bob_init(&b);
  for (int i = 0; i < 10; ++i)
    bob_update(&b, 0.0f, 0.1f);
  assert(b.phase == 0.0f && b.amount == 0.0f);
}

/**
 * @brief One walking frame, checked against the amplitudes
 *
 * @param b bob
 * @return horizontal magnitude
 */
static float walk_frame(bob_t *b) {
  bob_update(b, 120.0f, 1.0f / 60.0f);
  Vector2 o = bob_offset(b);
  assert(fabsf(o.x) <= BOB_X + EPS);
  assert(o.y <= EPS && o.y >= -BOB_Y - EPS);
  return fabsf(o.x);
}

/**
 * @brief Walking saturates the sway and keeps it inside the amplitudes
 *
 * @param none
 * @return none
 */
static void test_bounds(void) {
  bob_t b;
  bob_init(&b);
  float widest = 0.0f;
  for (int i = 0; i < 300; ++i)
    widest = fmaxf(widest, walk_frame(&b));
  assert(b.amount > 0.9f && widest > 1.0f);
}

/**
 * @brief Run frames at a speed
 *
 * @param b bob
 * @param speed speed
 * @param n frames
 * @return none
 */
static void run(bob_t *b, float speed, int n) {
  for (int i = 0; i < n; ++i)
    bob_update(b, speed, 1.0f / 60.0f);
}

/**
 * @brief Stopping eases the sway back to zero
 *
 * @param none
 * @return none
 */
static void test_idle_settles(void) {
  bob_t b;
  bob_init(&b);
  run(&b, 120.0f, 60);
  assert(b.amount > 0.9f);
  run(&b, 0.0f, 240);
  assert(b.amount < 0.01f);
}

/**
 * @brief A settled bob has a zero-size offset
 *
 * @param none
 * @return none
 */
static void test_settled_offset(void) {
  bob_t b;
  bob_init(&b);
  run(&b, 120.0f, 60);
  run(&b, 0.0f, 240);
  Vector2 o = bob_offset(&b);
  assert(fabsf(o.x) < 0.1f && fabsf(o.y) < 0.1f);
}

/**
 * @brief Two speeds over the same distance end at the same phase
 *
 * @param none
 * @return none
 */
static void test_phase_by_speed(void) {
  bob_t slow, fast;
  bob_init(&slow), bob_init(&fast);
  bob_update(&slow, 50.0f, 0.2f);
  bob_update(&fast, 100.0f, 0.1f);
  assert(fabsf(slow.phase - fast.phase) < EPS);
}

/**
 * @brief One frame is a small part of the cycle, so the swing is smooth
 *
 * @param none
 * @return none
 */
static void test_small_step(void) {
  bob_t b;
  bob_init(&b);
  bob_update(&b, 140.0f, 1.0f / 30.0f);
  assert(b.phase > 0.0f && b.phase < 0.4f);
}

int main(void) {
  test_init(), test_phase_by_distance();
  test_zero_speed(), test_bounds(), test_idle_settles();
  test_settled_offset();
  test_phase_by_speed();
  test_small_step();
  return 0;
}
