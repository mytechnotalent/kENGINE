/**
 * @file budget_test.c
 * @brief Tests of the frame budget
 * @author Kevin Thomas
 * @date December 26, 2026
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

#include "budget.h"
#include "campaign.h"
#include "sim.h"
#include "stopwatch.h"
#include "ticker.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>

// Most steps the game takes in one frame.
#define STEPS 5
// Steps played for the measurement.
#define TICKS 600

// Level in play.
static sim_t sim;

/**
 * @brief Whether two times are equal up to a rounding error
 *
 * @param a first time
 * @param b second time
 * @return true when they are close
 */
static bool near(float a, float b) { return fabsf(a - b) < 0.01f; }

/**
 * @brief Every moment of a frame belongs to exactly one part
 *
 * @param none
 * @return none
 */
static void test_parts(void) {
  budget_t b;
  budget_start(&b, 500.0), budget_end(&b, PART_UPDATE, 501.0);
  budget_end(&b, PART_DRAW, 503.5), budget_end(&b, PART_WAIT, 516.5);
  assert(b.ms[PART_UPDATE] == 1.0f && b.ms[PART_DRAW] == 2.5f);
  assert(b.ms[PART_WAIT] == 13.0f && budget_work(&b) == 3.5f);
  budget_start(&b, 516.5), assert(budget_work(&b) == 0.0f);
}

/**
 * @brief The budget of common screens
 *
 * @param none
 * @return none
 */
static void test_limits(void) {
  assert(near(budget_limit(60), 16.67f) && near(budget_limit(120), 8.33f));
  assert(near(budget_share(3.5f, 60), 21.0f));
  assert(near(budget_share(3.5f, 120), 42.0f));
  assert(near(budget_share(20.0f, 60), 120.0f));
}

/**
 * @brief After a pause of two seconds the game catches up STEPS steps only
 *
 * @param none
 * @return none
 */
static void test_catch_up(void) {
  ticker_t t;
  ticker_init(&t, SIM_DT);
  assert(ticker_update(&t, 2.0f, STEPS) == STEPS);
  assert(ticker_update(&t, SIM_DT, STEPS) <= STEPS);
}

/**
 * @brief STEPS steps fit into one frame, also on a slow computer
 *
 * @param none
 * @return none
 */
static void test_steps_fit(void) {
  assert(sim_load(&sim, CAMPAIGN[4].file, 2));
  double start = watch_ms();
  for (int i = 0; i < TICKS; ++i)
    sim_tick(&sim, &(cmd_t){.forward = 1.0f, .turn = 0.01f, .fire = true});
  float ms = (float)(watch_ms() - start) / TICKS;
  assert(budget_share(STEPS * ms, 60) < 100.0f);
}

int main(void) {
  test_parts(), test_limits(), test_catch_up(), test_steps_fit();
  puts("frame budget: every test passed");
  return 0;
}
