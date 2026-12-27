/**
 * @file prof_test.c
 * @brief Tests of the profiler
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
#include "prof.h"
#include "sim.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

// Steps played by the last test.
#define TICKS 600

// Every place in this text begins another name.
static const char NAMES[] =
    "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ";
// Time on the clock of the tests.
static double time_now;
// Two copies of a level.
static sim_t with, without;

/**
 * @brief Clock that only moves when a test moves it
 *
 * @param none
 * @return milliseconds
 */
static double fake_clock(void) { return time_now; }

/**
 * @brief Begin a test with an empty profiler and the fake clock
 *
 * @param none
 * @return none
 */
static void reset(void) { prof_clock(fake_clock), prof_enable(true); }

/**
 * @brief Inner zones are subtracted from the own time
 *
 * @param none
 * @return none
 */
static void test_nested(void) {
  reset(), prof_begin("frame"), time_now += 2.0;
  prof_begin("walls"), time_now += 5.0, prof_next("sprites"), time_now += 3.0;
  prof_end(), time_now += 1.0, prof_end();
  zone_t f = prof_zone(0), w = prof_zone(1), s = prof_zone(2);
  assert(prof_count() == 3 && f.total == 11.0 && prof_own(&f) == 3.0);
  assert(prof_own(&w) == 5.0 && prof_own(&s) == 3.0);
}

/**
 * @brief The same name is the same zone, wherever its text is stored
 *
 * @param none
 * @return none
 */
static void test_same_name(void) {
  char other[] = "walls";
  reset(), prof_begin("walls"), time_now += 1.0, prof_end();
  prof_begin(other), time_now += 2.0, prof_end();
  zone_t z = prof_zone(0);
  assert(prof_count() == 1 && z.calls == 2 && z.total == 3.0);
}

/**
 * @brief Nothing is stored while the profiler is off
 *
 * @param none
 * @return none
 */
static void test_off(void) {
  prof_enable(false), prof_begin("walls"), prof_end();
  assert(prof_count() == 0);
  reset(), prof_end(), prof_begin("walls"), prof_end();
  assert(prof_count() == 1);
}

/**
 * @brief Open many zones inside each other
 *
 * @param n number of zones
 * @return none
 */
static void open_many(int n) {
  static char names[ZONE_MAX + 8][8];
  for (int i = 0; i < n; ++i)
    snprintf(names[i], sizeof(names[i]), "z%d", i), prof_begin(names[i]);
}

/**
 * @brief Too many zones, too deep: nothing breaks and the outer time is right
 *
 * @param none
 * @return none
 */
static void test_full(void) {
  reset(), prof_begin("outer"), open_many(ZONE_MAX + 8), time_now += 4.0;
  for (int i = 0; i < ZONE_MAX + 9; ++i)
    prof_end();
  assert(prof_count() <= ZONE_MAX && prof_zone(0).total == 4.0);
}

/**
 * @brief More names than places: the first ones stay, the rest is dropped
 *
 * @param none
 * @return none
 */
static void test_many(void) {
  reset();
  for (int i = 0; i < ZONE_MAX + 8; ++i)
    prof_begin(NAMES + i), prof_end();
  assert(prof_count() == ZONE_MAX && prof_zone(0).calls == 1);
}

/**
 * @brief Play some steps
 *
 * @param s simulation
 * @param on true with the profiler
 * @return none
 */
static void play(sim_t *s, bool on) {
  prof_enable(on);
  assert(sim_load(s, CAMPAIGN[0].file, 1));
  for (int i = 0; i < TICKS; ++i)
    sim_tick(s, &(cmd_t){.forward = 1.0f, .turn = 0.02f, .fire = true});
}

/**
 * @brief The profiler does not change the game, and sees every step
 *
 * @param none
 * @return none
 */
static void test_sim(void) {
  play(&without, false), play(&with, true);
  assert(memcmp(&with, &without, sizeof(with)) == 0);
  zone_t z = prof_zone(0);
  assert(strcmp(z.name, "step") == 0 && z.calls == with.tick);
  assert(prof_count() == 7);
}

int main(void) {
  test_nested(), test_same_name(), test_off(), test_full(), test_many();
  test_sim();
  puts("profiler: every test passed");
  return 0;
}
