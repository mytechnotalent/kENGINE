/**
 * @file lift_test.c
 * @brief Tests for the moving floor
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

#include "lift.h"
#include <assert.h>
#include <math.h>

// Tolerance for float comparisons.
#define EPS 0.001f
// Update step.
#define STEP 0.05f

/**
 * @brief A new lift rests at the bottom
 *
 * @param none
 * @return none
 */
static void test_init(void) {
  lift_t l;
  lift_init(&l, 0.0f, 4.0f);
  assert(lift_height(&l) == 0.0f);
}

/**
 * @brief Run a lift to rest, summing the rider's deltas
 *
 * @param l lift
 * @return total feet moved
 */
static float ride(lift_t *l) {
  float feet = 0.0f, delta;
  for (int i = 0; i < 50; ++i)
    if (lift_update(l, STEP, &delta))
      feet += delta;
  return feet;
}

/**
 * @brief Summed deltas equal the height change
 *
 * @param none
 * @return none
 */
static void test_rise(void) {
  lift_t l;
  lift_init(&l, 0.0f, 4.0f);
  lift_trigger(&l);
  float feet = ride(&l);
  assert(fabsf(feet - lift_height(&l)) < EPS);
  assert(fabsf(lift_height(&l) - 4.0f) < EPS);
}

/**
 * @brief Run a lift for some steps, keeping the last delta
 *
 * @param l lift
 * @param n steps
 * @return the last delta
 */
static float run_lift(lift_t *l, int n) {
  float delta = 0.0f;
  for (int i = 0; i < n; ++i)
    lift_update(l, STEP, &delta);
  return delta;
}

/**
 * @brief A settled lift reports no delta
 *
 * @param none
 * @return none
 */
static void test_settle(void) {
  lift_t l;
  lift_init(&l, 0.0f, 4.0f);
  lift_trigger(&l);
  assert(run_lift(&l, 200) == 0.0f);
}

/**
 * @brief A rider is carried while the lift moves
 *
 * @param none
 * @return none
 */
static void test_rider(void) {
  lift_t l;
  lift_init(&l, 0.0f, 4.0f);
  lift_trigger(&l);
  float carried = run_lift(&l, 1);
  assert(carried > EPS);
}

/**
 * @brief Feet stand on the platform only when they touch it
 *
 * @param none
 * @return none
 */
static void test_supports(void) {
  lift_t l;
  lift_init(&l, 0.0f, 4.0f);
  assert(lift_supports(&l, 0.0f) && lift_supports(&l, 0.01f));
  assert(!lift_supports(&l, 0.5f) && !lift_supports(&l, -0.5f));
}

/**
 * @brief A rider moved by the deltas touches the platform on every frame
 *
 * @param none
 * @return none
 */
static void test_touching(void) {
  lift_t l;
  float feet = 0.0f, delta;
  lift_init(&l, 0.0f, 4.0f);
  lift_trigger(&l);
  for (int i = 0; i < 200; ++i, feet += delta)
    lift_update(&l, STEP, &delta), assert(lift_supports(&l, feet + delta));
}

int main(void) {
  test_init(), test_rise();
  test_settle(), test_rider();
  test_supports(), test_touching();
  return 0;
}
