/**
 * @file goals_test.c
 * @brief Tests of the limits, and of all measuring parts together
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
#include "frametime.h"
#include "goals.h"
#include "laps.h"
#include "prof.h"
#include "sim.h"
#include "stopwatch.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

// Frames of the made-up second.
#define FRAMES 60

// Time on the clock of the tests.
static double now;
// Level in play.
static sim_t sim;

/**
 * @brief Clock that only moves when the test moves it
 *
 * @param none
 * @return milliseconds
 */
static double clock_now(void) { return now; }

/**
 * @brief Every goal has a name, a unit and a limit
 *
 * @param none
 * @return none
 */
static void test_table(void) {
  for (int i = 0; i < GOAL_COUNT; ++i) {
    assert(strlen(GOALS[i].name) > 0 && GOALS[i].limit > 0.0f);
    assert(strcmp(GOALS[i].unit, "ms") == 0 || i == GOAL_MEMORY);
  }
  assert(GOALS[GOAL_JERK].limit <= budget_limit(60) + 0.1f);
  assert(GOALS[GOAL_WORK].limit < GOALS[GOAL_JERK].limit);
}

/**
 * @brief The limit itself is still good, a value that is no number is not
 *
 * @param none
 * @return none
 */
static void test_limit(void) {
  assert(goal_met(GOAL_WORK, 0.5f) && goal_met(GOAL_WORK, 4.0f));
  assert(!goal_met(GOAL_WORK, 4.01f) && !goal_met(GOAL_WORK, NAN));
  assert(fabsf(goal_used(GOAL_WORK, 1.0f) - 25.0f) < 0.001f);
}

/**
 * @brief One made-up frame: 1 ms of steps, 2 ms of drawing, then waiting
 *
 * @param f receives the work of the frame
 * @return none
 */
static void frame(frametime_t *f) {
  budget_t b;
  budget_start(&b, now), prof_begin("step"), now += 1.0, prof_end();
  budget_end(&b, PART_UPDATE, now), prof_begin("walls"), now += 2.0, prof_end();
  budget_end(&b, PART_DRAW, now), now += 13.0;
  budget_end(&b, PART_WAIT, now), frametime_add(f, budget_work(&b));
}

/**
 * @brief Work and zones of the made-up frames
 *
 * @param f work of all frames
 * @return none
 */
static void check_frames(const frametime_t *f) {
  pace_t p = frametime_pace(f);
  assert(p.average == 3.0f && goal_met(GOAL_WORK, p.slow));
  assert(prof_zone(0).total == FRAMES && prof_zone(1).total == FRAMES * 2.0);
}

/**
 * @brief Stopwatch, budget, frame times, profiler and laps agree
 *
 * @param none
 * @return none
 */
static void test_together(void) {
  frametime_t f = {0};
  laps_t l;
  prof_clock(clock_now), prof_enable(true), laps_start(&l, now);
  for (int i = 0; i < FRAMES; ++i)
    frame(&f);
  assert(laps_mark(&l, "second", now) == FRAMES * 16.0f), check_frames(&f);
}

/**
 * @brief The real levels load within their limit
 *
 * @param none
 * @return none
 */
static void test_levels(void) {
  for (int i = 0; i < CAMPAIGN_COUNT; ++i) {
    double begin = watch_ms();
    assert(sim_load(&sim, CAMPAIGN[i].file, 1));
    assert(goal_met(GOAL_LEVEL, (float)(watch_ms() - begin)));
  }
}

int main(void) {
  test_table(), test_limit(), test_together(), test_levels();
  puts("performance goals: every test passed");
  return 0;
}
