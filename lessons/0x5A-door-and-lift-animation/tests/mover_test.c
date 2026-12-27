/**
 * @file mover_test.c
 * @brief Tests for the moving-height state machine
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

#include "mover.h"
#include <assert.h>

// Tolerance for float comparisons.
#define EPS 0.001f
// Fixed update step used by run.
#define STEP 0.1f

/**
 * @brief Run the mover for a number of seconds
 *
 * @param m mover
 * @param seconds time
 * @return none
 */
static void run(mover_t *m, float seconds) {
  for (float t = 0.0f; t < seconds; t += STEP)
    mover_update(m, STEP);
}

/**
 * @brief A new mover is closed at the low stop
 *
 * @param none
 * @return none
 */
static void test_init(void) {
  mover_t m;
  mover_init(&m, 10.0f, 110.0f, 100.0f, 1.0f);
  assert(m.height == 10.0f && m.state == MOVE_CLOSED);
}

/**
 * @brief Triggering raises the height over time
 *
 * @param none
 * @return none
 */
static void test_rise(void) {
  mover_t m;
  mover_init(&m, 0.0f, 100.0f, 200.0f, 1.0f);
  mover_trigger(&m);
  assert(m.state == MOVE_OPENING);
  run(&m, 0.3f);
  assert(m.height > 0.0f && m.height < 100.0f);
}

/**
 * @brief The rise ends at the open state
 *
 * @param none
 * @return none
 */
static void test_open(void) {
  mover_t m;
  mover_init(&m, 0.0f, 100.0f, 200.0f, 1.0f);
  mover_trigger(&m);
  run(&m, 1.0f);
  assert(m.height == 100.0f && m.state == MOVE_OPEN);
}

/**
 * @brief A mover opened and past its rise
 *
 * @param m mover
 * @return none
 */
static void opened(mover_t *m) {
  mover_init(m, 0.0f, 100.0f, 200.0f, 1.0f);
  mover_trigger(m);
  run(m, 1.0f);
}

/**
 * @brief The open state waits and then closes
 *
 * @param none
 * @return none
 */
static void test_wait_close(void) {
  mover_t m;
  opened(&m);
  assert(m.state == MOVE_OPEN);
  run(&m, 0.6f);
  assert(m.state == MOVE_CLOSING);
}

/**
 * @brief Closing reaches the low stop and stops
 *
 * @param none
 * @return none
 */
static void test_close(void) {
  mover_t m;
  mover_init(&m, 0.0f, 100.0f, 200.0f, 0.5f);
  mover_trigger(&m);
  run(&m, 3.0f);
  assert(m.height == 0.0f && m.state == MOVE_CLOSED);
}

/**
 * @brief A mover triggered and run into its closing state
 *
 * @param m mover
 * @return none
 */
static void closing(mover_t *m) {
  mover_init(m, 0.0f, 100.0f, 200.0f, 0.5f);
  mover_trigger(m);
  run(m, 1.1f);
}

/**
 * @brief Triggering while closing reverses the mover
 *
 * @param none
 * @return none
 */
static void test_reverse(void) {
  mover_t m;
  closing(&m);
  assert(m.state == MOVE_CLOSING);
  mover_trigger(&m);
  assert(m.state == MOVE_OPENING);
}

/**
 * @brief Triggering while open restarts the wait
 *
 * @param none
 * @return none
 */
static void test_retrigger(void) {
  mover_t m;
  opened(&m);
  run(&m, 0.8f);
  mover_trigger(&m);
  run(&m, 0.4f);
  assert(m.state == MOVE_OPEN);
}

/**
 * @brief Fraction and blocking follow the height
 *
 * @param none
 * @return none
 */
static void test_fraction(void) {
  mover_t m;
  mover_init(&m, 0.0f, 100.0f, 100.0f, 1.0f);
  assert(mover_fraction(&m) == 0.0f && mover_blocking(&m));
  m.height = 80.0f;
  assert(mover_fraction(&m) > 0.79f && !mover_blocking(&m));
}

int main(void) {
  test_init(), test_rise(), test_open();
  test_wait_close(), test_close();
  test_reverse(), test_retrigger(), test_fraction();
  return 0;
}
