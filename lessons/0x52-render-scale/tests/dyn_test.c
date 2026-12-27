/**
 * @file dyn_test.c
 * @brief Tests for the dynamic resolution controller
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

#include "dyn.h"
#include <assert.h>
#include <math.h>

// Tolerance for float comparisons.
#define EPS 0.001f

/**
 * @brief Init starts at full scale
 *
 * @param none
 * @return none
 */
static void test_init(void) {
  dyn_t d;
  dyn_init(&d, 16.0f, 0.5f, 1.0f);
  assert(d.scale == 1.0f && d.target_ms == 16.0f);
  assert(d.min == 0.5f && d.max == 1.0f);
}

/**
 * @brief Over budget shrinks the scale
 *
 * @param none
 * @return none
 */
static void test_decide(void) {
  dyn_t d;
  dyn_init(&d, 16.0f, 0.5f, 1.0f);
  assert(dyn_update(&d, 20.0f) < 1.0f);
}

/**
 * @brief Well under budget grows the scale
 *
 * @param none
 * @return none
 */
static void test_decide_up(void) {
  dyn_t d;
  dyn_init(&d, 16.0f, 0.5f, 1.0f);
  dyn_update(&d, 20.0f);
  float after_down = d.scale;
  assert(dyn_update(&d, 10.0f) > after_down);
}

/**
 * @brief On budget holds the scale
 *
 * @param none
 * @return none
 */
static void test_decide_hold(void) {
  dyn_t d;
  dyn_init(&d, 16.0f, 0.5f, 1.0f);
  float start = d.scale;
  assert(fabsf(dyn_update(&d, 16.0f) - start) < EPS);
}

/**
 * @brief Feed a frame time many times
 *
 * @param d dynamics
 * @param ms frame time
 * @return none
 */
static void feed(dyn_t *d, float ms) {
  for (int i = 0; i < 100; ++i)
    dyn_update(d, ms);
}

/**
 * @brief The scale never leaves its limits
 *
 * @param none
 * @return none
 */
static void test_clamp(void) {
  dyn_t d;
  dyn_init(&d, 16.0f, 0.5f, 1.0f);
  feed(&d, 100.0f);
  assert(d.scale == 0.5f);
  feed(&d, 1.0f);
  assert(d.scale == 1.0f);
}

/**
 * @brief Sizes round and stay usable
 *
 * @param none
 * @return none
 */
static void test_size(void) {
  assert(dyn_size(800, 0.5f) == 400);
  assert(dyn_size(800, 0.333f) == 266 && dyn_size(800, 0.3335f) == 267);
  assert(dyn_size(10, 0.5f) == 16);
}

/**
 * @brief The scale recovers from work time, but not from capped frame time
 *
 * @param none
 * @return none
 */
static void test_recover(void) {
  dyn_t d;
  dyn_init(&d, 16.7f, 0.5f, 1.0f);
  feed(&d, 25.0f);
  feed(&d, 1000.0f / 60.0f);
  assert(d.scale == 0.5f);
  feed(&d, 2.0f), assert(d.scale == 1.0f);
}

/**
 * @brief A load that follows the pixel count settles between the limits
 *
 * @param none
 * @return none
 */
static void test_settle(void) {
  dyn_t d;
  dyn_init(&d, 16.7f, 0.5f, 1.0f);
  for (int i = 0; i < 200; ++i)
    dyn_update(&d, 1.0f + 24.0f * d.scale * d.scale);
  assert(fabsf(d.scale - 0.8f) < EPS);
}

int main(void) {
  test_recover(), test_settle();
  test_init(), test_decide(), test_decide_up(), test_decide_hold();
  test_clamp(), test_size();
  return 0;
}
