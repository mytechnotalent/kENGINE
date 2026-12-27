/**
 * @file body_test.c
 * @brief Tests for the vertical body physics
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
 * FROM, CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS
 * IN THE SOFTWARE.
 */

#include "body.h"
#include <assert.h>
#include <math.h>

// Tolerance for float comparisons.
#define EPS 0.001f
// A tall space.
static const bounds_t ROOM = {0.0f, 4.0f};
// Update step.
#define STEP 0.05f

/**
 * @brief Run the body for a number of steps
 *
 * @param b body
 * @param s space
 * @param steps count
 * @return none
 */
static void run(body_t *b, bounds_t s, int steps) {
  for (int i = 0; i < steps; ++i)
    body_step(b, s, STEP);
}

/**
 * @brief A resting body stays on the floor
 *
 * @param none
 * @return none
 */
static void test_rest(void) {
  body_t b = {0.0f, 0.0f, false};
  run(&b, ROOM, 10);
  assert(b.grounded && fabsf(b.z) < EPS && b.vz == 0.0f);
}

/**
 * @brief A falling body lands and stops
 *
 * @param none
 * @return none
 */
static void test_fall(void) {
  body_t b = {3.0f, 0.0f, false};
  run(&b, ROOM, 1);
  assert(b.z < 3.0f && !b.grounded);
  run(&b, ROOM, 100);
  assert(b.grounded && fabsf(b.z) < EPS);
}

/**
 * @brief A grounded body with an upward velocity
 *
 * @param none
 * @return body
 */
static body_t jumping(void) {
  body_t b = {0.0f, 0.0f, false};
  body_step(&b, ROOM, STEP);
  body_jump(&b);
  return b;
}

/**
 * @brief A jump leaves the floor
 *
 * @param none
 * @return none
 */
static void test_jump(void) {
  body_t b = jumping();
  assert(b.vz > 0.0f);
  assert(!body_jump(&b));
}

/**
 * @brief A jump comes back down
 *
 * @param none
 * @return none
 */
static void test_jump_returns(void) {
  body_t b = jumping();
  body_step(&b, ROOM, STEP);
  assert(b.z > 0.0f);
  run(&b, ROOM, 100);
  assert(b.grounded);
}

/**
 * @brief The ceiling stops a rising body without reversing it
 *
 * @param none
 * @return none
 */
static void test_ceiling(void) {
  body_t b = {1.5f, 8.0f, false};
  body_step(&b, (bounds_t){0.0f, 2.0f}, STEP);
  assert(fabsf(b.z - (2.0f - BODY_HEIGHT)) < EPS);
  assert(b.vz == 0.0f);
}

/**
 * @brief A descending body keeps falling through the clamp
 *
 * @param none
 * @return none
 */
static void test_descend(void) {
  body_t b = {1.5f, -5.0f, false};
  body_step(&b, (bounds_t){0.0f, 2.0f}, STEP);
  assert(b.vz < 0.0f);
  run(&b, (bounds_t){0.0f, 2.0f}, 20);
  assert(b.grounded);
}

/**
 * @brief The eye sits above the feet
 *
 * @param none
 * @return none
 */
static void test_eye(void) {
  body_t b = {1.0f, 0.0f, true};
  assert(fabsf(body_eye(&b, 1.6f) - 2.6f) < EPS);
}

int main(void) {
  test_rest(), test_fall();
  test_jump(), test_jump_returns(), test_ceiling();
  test_descend(), test_eye();
  return 0;
}
