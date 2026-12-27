/**
 * @file soakrun.c
 * @brief Long runs with random input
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

#include "soakrun.h"
#include "bot.h"
#include "campaign.h"
#include <stddef.h>
#include <string.h>

// Steps the bot plays before the random hands take over, and back.
#define TURN_STEPS 600

// Level, bot and hands of the run.
static sim_t sim;
static bot_t bot;
static hands_t hands;

/**
 * @brief Count the events of the last step
 *
 * @param r result
 * @return none
 */
static void count_events(soak_result_t *r) {
  for (int i = 0; i < EVENT_KINDS; ++i)
    r->events[i] += sim.events >> i & 1u;
}

/**
 * @brief Remember the first broken rule
 *
 * @param r result
 * @param level level from 0
 * @param seed seed
 * @return true when a rule was broken in this step
 */
static bool judge(soak_result_t *r, int level, int seed) {
  const char *rule = soak_broken(&sim);
  if (rule == NULL)
    return false;
  if (r->broken++ == 0)
    r->rule = rule, r->level = level, r->seed = seed, r->tick = sim.tick;
  return true;
}

/**
 * @brief Decide who plays the next step
 *
 * @param seed seed, even for taking turns
 * @return command
 */
static cmd_t choose(int seed) {
  bool bots_turn = seed % 2 == 0 && sim.tick / TURN_STEPS % 2 == 0;
  return bots_turn ? bot_think(&bot, &sim) : soak_command(&hands);
}

/**
 * @brief Play and check one step
 *
 * @param r result
 * @param level level from 0
 * @param seed seed
 * @return true while the run goes on
 */
static bool step(soak_result_t *r, int level, int seed) {
  cmd_t c = choose(seed);
  sim_tick(&sim, &c);
  ++r->steps, count_events(r);
  return !judge(r, level, seed) && sim.status == SIM_PLAYING;
}

void soak_run(soak_result_t *r, int level, int seed, int steps) {
  if (!sim_load(&sim, CAMPAIGN[level].file, seed % 3))
    return;
  memset(&bot, 0, sizeof(bot)), soak_hands(&hands, (unsigned)seed);
  while (steps > 0 && step(r, level, seed))
    --steps;
  r->done += sim.status == SIM_DONE, r->dead += sim.status == SIM_DEAD;
}
