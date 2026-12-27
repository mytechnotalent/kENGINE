/**
 * @file ending_test.c
 * @brief Tests for the results of a level and of the run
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

#include "bot.h"
#include "ending.h"
#include "flow.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

// Level in play.
static sim_t sim;
// Run.
static flow_t flow;
// Player.
static bot_t bot;

/**
 * @brief Percentages are rounded down, and nothing to count means 100
 *
 * @param none
 * @return none
 */
static void test_percent(void) {
  assert(ending_percent(0, 7) == 0 && ending_percent(7, 7) == 100);
  assert(ending_percent(1, 3) == 33 && ending_percent(2, 3) == 66);
  assert(ending_percent(199, 200) == 99);
  assert(ending_percent(0, 0) == 100);
}

/**
 * @brief Steps become minutes and seconds
 *
 * @param none
 * @return none
 */
static void test_time(void) {
  assert(strcmp(ending_time(0), "0:00") == 0);
  assert(strcmp(ending_time(59), "0:00") == 0);
  assert(strcmp(ending_time(60), "0:01") == 0);
  assert(strcmp(ending_time(7500), "2:05") == 0);
  assert(strcmp(ending_time(216000), "60:00") == 0);
}

/**
 * @brief Rank for a number of kills and secrets out of 100 and 4
 *
 * @param kills enemies beaten
 * @param secrets secrets found
 * @param want expected rank
 * @return none
 */
static void check_rank(int kills, int secrets, const char *want) {
  tally_t t = {.kills = kills, .enemies = 100};
  t.secrets = secrets, t.secret_total = 4;
  assert(strcmp(ending_rank(&t), want) == 0);
}

/**
 * @brief The three ranks on both sides of their limits
 *
 * @param none
 * @return none
 */
static void test_rank(void) {
  check_rank(100, 4, "Keeper"), check_rank(100, 3, "Hunter");
  check_rank(99, 4, "Hunter"), check_rank(75, 0, "Hunter");
  check_rank(74, 4, "Survivor"), check_rank(0, 0, "Survivor");
}

/**
 * @brief Let the bot play one step
 *
 * @param none
 * @return none
 */
static void play_step(void) {
  cmd_t c = bot_think(&bot, &sim);
  sim_tick(&sim, &c);
}

/**
 * @brief Let the bot finish the current level, and count it
 *
 * @param none
 * @return none
 */
static void play_level(void) {
  bot = (bot_t){0}, assert(flow_enter(&flow, &sim));
  while (sim.status == SIM_PLAYING)
    play_step();
  assert(sim.status == SIM_DONE);
  bool more = flow_finish(&flow, &sim);
  assert(more == (flow.level < CAMPAIGN_COUNT));
}

/**
 * @brief Print one line of results as the screen shows them
 *
 * @param name level, or the run
 * @param t counters
 * @param ticks steps
 * @return none
 */
static void print(const char *name, const tally_t *t, int ticks) {
  printf("%-14s kills %3d%%  items %3d%%  secrets %3d%%  time %5s  score %d\n",
         name, ending_percent(t->kills, t->enemies),
         ending_percent(t->items, t->item_total),
         ending_percent(t->secrets, t->secret_total), ending_time(ticks),
         t->score);
}

/**
 * @brief The results of the run are the sums over its levels
 *
 * @param none
 * @return none
 */
static void test_totals(void) {
  int ticks = 0, score = 0;
  for (int i = 0; i < CAMPAIGN_COUNT; ++i) {
    play_level(), print(CAMPAIGN[i].name, &sim.tally, sim.tick);
    ticks += sim.tick, score += sim.tally.score;
  }
  assert(flow.ticks == ticks && flow.total.score == score);
}

int main(void) {
  test_percent(), test_time(), test_rank();
  flow_new(&flow, 1), test_totals();
  print("The whole run", &flow.total, flow.ticks);
  printf("ending: rank %s, totals are the sums: ok\n",
         ending_rank(&flow.total));
  return 0;
}
