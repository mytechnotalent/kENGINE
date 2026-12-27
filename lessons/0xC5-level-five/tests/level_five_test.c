/**
 * @file level_five_test.c
 * @brief Tests for the bot, and the proof that five levels can be won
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

#include "sim.h"
#include "campaign.h"
#include "bot.h"
#include "player.h"
#include "raymath.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

// Longest game of the bot in steps: five minutes.
#define LIMIT (5 * 60 * 60)
// Steps in one second.
#define SECOND 60

// Level under test.
static sim_t s;
// Bot that plays it.
static bot_t bot;

/**
 * @brief Let the bot play the loaded level to its end
 *
 * @param none
 * @return steps played
 */
static int play(void) {
  memset(&bot, 0, sizeof(bot));
  while (s.status == SIM_PLAYING && s.tick < LIMIT) {
    cmd_t c = bot_think(&bot, &s);
    sim_tick(&s, &c);
  }
  return s.tick;
}

/**
 * @brief Remove every thing and put one enemy on the map
 *
 * @param k kind
 * @param x position to the right
 * @param y position downward
 * @return the enemy
 */
static ent_t *lone(kind_t k, float x, float y) {
  for (int i = 0; i < ENT_MAX; ++i)
    s.ents[i].kind = K_NONE;
  s.ents[0] = (ent_t){.kind = k, .pos = {x, y}, .hp = KINDS[k].hp};
  s.ents[0].z = level_floor(&s.level, s.ents[0].pos, 0.1f);
  return &s.ents[0];
}

/**
 * @brief Bot plays one level and leaves it by the exit
 *
 * @param level place in the campaign, from 0
 * @param skill 0 easy, 1 normal, 2 hard
 * @return none
 */
static void finish(int level, int skill) {
  assert(sim_load(&s, CAMPAIGN[level].file, skill));
  float seconds = (float)play() * SIM_DT;
  assert(s.status == SIM_DONE);
  printf("%-13s skill %d  %5.1f s  health %3.0f  kills %2d of %2d\n",
         CAMPAIGN[level].name, skill, seconds, ceilf(s.player.health.hp),
         s.tally.kills, s.tally.enemies);
}

/**
 * @brief The bot wins levels one to five on all three difficulties
 *
 * It starts every level with a pistol and 50 bullets, like a new player.
 *
 * @param none
 * @return none
 */
static void test_five_levels(void) {
  for (int level = 0; level < 5; ++level)
    for (int skill = 0; skill < 3; ++skill)
      finish(level, skill);
}

/**
 * @brief The same level played twice is the same game, step by step
 *
 * @param none
 * @return none
 */
static void test_repeat(void) {
  assert(sim_load(&s, CAMPAIGN[0].file, 1));
  int steps = play(), score = s.tally.score;
  Vector2 end = s.player.pos;
  assert(sim_load(&s, CAMPAIGN[0].file, 1));
  assert(play() == steps && s.tally.score == score);
  assert(s.player.pos.x == end.x && s.player.pos.y == end.y);
}

/**
 * @brief Start level one and let some steps pass before the bot wakes up
 *
 * @param steps steps in which nobody plays
 * @return none
 */
static void wait_first(int steps) {
  assert(sim_load(&s, CAMPAIGN[0].file, 1));
  for (int i = 0; i < steps; ++i)
    sim_tick(&s, &(cmd_t){0});
}

/**
 * @brief A fresh bot can take over at any step, not only at step 0
 *
 * @param none
 * @return none
 */
static void test_late_start(void) {
  for (int steps = 0; steps < 25; ++steps) {
    wait_first(steps), memset(&bot, 0, sizeof(bot));
    bot_think(&bot, &s), assert(bot.ready);
  }
  wait_first(13), play();
  assert(s.status == SIM_DONE);
}

/**
 * @brief Whether one command stays within what a player can do
 *
 * @param c command
 * @return true when it does
 */
static bool allowed(cmd_t c) {
  return fabsf(c.turn) <= 0.07f && fabsf(c.tilt) <= 0.07f &&
         fabsf(c.forward) <= 1.001f && fabsf(c.strafe) <= 1.001f;
}

/**
 * @brief The bot obeys the limits of a player
 *
 * @param none
 * @return none
 */
static void test_limits(void) {
  memset(&bot, 0, sizeof(bot));
  assert(sim_load(&s, CAMPAIGN[4].file, 1));
  while (s.tick < 30 * SECOND) {
    cmd_t c = bot_think(&bot, &s);
    assert(allowed(c)), sim_tick(&s, &c);
  }
}

/**
 * @brief Thinking never changes the game
 *
 * @param none
 * @return none
 */
static void test_read_only(void) {
  static sim_t copy;
  memset(&bot, 0, sizeof(bot));
  assert(sim_load(&s, CAMPAIGN[4].file, 1));
  memcpy(&copy, &s, sizeof(s));
  bot_think(&bot, &s);
  assert(memcmp(&copy, &s, sizeof(s)) == 0);
}

/**
 * @brief Cell the bot wants to walk to when only one item exists
 *
 * @param k item kind
 * @return cell index
 */
static int goal_for(kind_t k) {
  memset(&bot, 0, sizeof(bot));
  lone(k, 20.5f, 28.5f);
  bot_think(&bot, &s);
  return bot.target;
}

/**
 * @brief The bot ignores a weapon it owns and a medkit it does not need
 *
 * @param none
 * @return none
 */
static void test_useful_only(void) {
  int cell = 28 * 44 + 20;
  assert(sim_load(&s, CAMPAIGN[4].file, 1));
  assert(goal_for(K_CHAINGUN) == cell && goal_for(K_MEDKIT) != cell);
  s.player.owned[WEAPON_CHAINGUN] = true, s.player.health.hp = 50.0f;
  assert(goal_for(K_CHAINGUN) != cell && goal_for(K_MEDKIT) == cell);
}

// Every test, in the order they run.
static void (*const TESTS[])(void) = {test_five_levels, test_repeat,
                                      test_late_start,  test_limits,
                                      test_read_only,   test_useful_only};

/**
 * @brief Run every test
 *
 * @param none
 * @return 0 when all pass
 */
int main(void) {
  for (size_t i = 0; i < sizeof(TESTS) / sizeof(TESTS[0]); ++i)
    TESTS[i]();
  puts("level five: all tests passed");
  return 0;
}
