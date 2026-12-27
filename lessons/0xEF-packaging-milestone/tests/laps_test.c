/**
 * @file laps_test.c
 * @brief Tests of the laps and of the loading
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

#include "campaign.h"
#include "laps.h"
#include "sim.h"
#include "stopwatch.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

// Longest time a level may need to load, in milliseconds.
#define LEVEL_LIMIT 500.0f

// Level in play.
static sim_t sim;

/**
 * @brief Each lap begins where the last one ended
 *
 * @param none
 * @return none
 */
static void test_laps(void) {
  laps_t l;
  laps_start(&l, 1000.0), assert(laps_total(&l) == 0.0f);
  assert(laps_mark(&l, "window", 1150.0) == 150.0f);
  assert(laps_mark(&l, "sounds", 1180.0) == 30.0f);
  assert(l.count == 2 && laps_total(&l) == 180.0f);
  assert(strcmp(l.name[1], "sounds") == 0 && l.ms[0] == 150.0f);
}

/**
 * @brief Too many laps lose no time
 *
 * @param none
 * @return none
 */
static void test_full(void) {
  laps_t l;
  laps_start(&l, 0.0);
  for (int i = 1; i <= LAP_MAX + 3; ++i)
    laps_mark(&l, "lap", i);
  assert(l.count == LAP_MAX && l.ms[LAP_MAX - 1] == 4.0f);
  assert(laps_total(&l) == (float)(LAP_MAX + 3));
}

/**
 * @brief A new start forgets the old laps
 *
 * @param none
 * @return none
 */
static void test_restart(void) {
  laps_t l;
  laps_start(&l, 0.0), laps_mark(&l, "old", 70.0), laps_start(&l, 100.0);
  assert(l.count == 0 && laps_mark(&l, "new", 101.0) == 1.0f);
  assert(laps_total(&l) == 1.0f);
}

/**
 * @brief Every level loads within the limit, also on a slow computer
 *
 * @param none
 * @return none
 */
static void test_levels(void) {
  laps_t l;
  laps_start(&l, watch_ms());
  for (int i = 0; i < CAMPAIGN_COUNT; ++i) {
    assert(sim_load(&sim, CAMPAIGN[i].file, 1));
    assert(laps_mark(&l, CAMPAIGN[i].name, watch_ms()) < LEVEL_LIMIT);
  }
}

int main(void) {
  test_laps(), test_full(), test_restart(), test_levels();
  puts("load time: every test passed");
  return 0;
}
