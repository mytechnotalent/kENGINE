/**
 * @file campaign_flow_test.c
 * @brief Tests for the way from level to level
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
#include "flow.h"
#include "player.h"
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
// Run under test.
static flow_t f;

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
 * @brief Start a run and its first level
 *
 * @param none
 * @return none
 */
static void begin(void) {
  flow_new(&f, 1);
  assert(flow_enter(&f, &s));
}

/**
 * @brief A new run starts at level one with a pistol and nothing counted
 *
 * @param none
 * @return none
 */
static void test_new(void) {
  begin();
  assert(f.level == 0 && !f.carrying && f.ticks == 0 && f.total.score == 0);
  assert(s.player.ammo[AMMO_BULLETS] == 50 && s.skill == 1);
}

/**
 * @brief Finish level one with a shotgun, 42 health and the red key
 *
 * @param none
 * @return none
 */
static void go_to_two(void) {
  begin();
  s.player.health.hp = 42.0f, s.player.health.armor = 17.0f;
  s.player.owned[WEAPON_SHOTGUN] = true, s.player.weapon = WEAPON_SHOTGUN;
  s.player.ammo[AMMO_SHELLS] = 9, s.player.keys[0] = true;
  assert(flow_finish(&f, &s) && f.level == 1 && flow_enter(&f, &s));
}

/**
 * @brief Health, armor, weapons and rounds go along
 *
 * @param none
 * @return none
 */
static void test_carry(void) {
  go_to_two();
  assert(s.player.health.hp == 42.0f && s.player.health.armor == 17.0f);
  assert(s.player.owned[WEAPON_SHOTGUN] && s.player.weapon == WEAPON_SHOTGUN);
  assert(s.player.ammo[AMMO_SHELLS] == 9);
}

/**
 * @brief Keys stay behind, and the new level has its own start
 *
 * @param none
 * @return none
 */
static void test_left_behind(void) {
  go_to_two();
  assert(!s.player.keys[0] && s.tick == 0 && s.tally.score == 0);
  assert(s.player.pos.x == 2.5f && s.player.pos.y == 3.5f);
}

/**
 * @brief Another try gives back what the player had when the level began
 *
 * @param none
 * @return none
 */
static void test_retry(void) {
  go_to_two(), s.player.ammo[AMMO_SHELLS] = 0, player_hurt(&s, 200.0f);
  assert(s.status == SIM_DEAD && flow_enter(&f, &s));
  assert(f.level == 1 && s.status == SIM_PLAYING && s.tick == 0);
  assert(s.player.ammo[AMMO_SHELLS] == 9 && s.player.health.hp == 42.0f);
}

/**
 * @brief A death adds nothing to the totals
 *
 * @param none
 * @return none
 */
static void test_death_is_free(void) {
  begin(), s.tally.score = 500, player_hurt(&s, 200.0f);
  assert(flow_enter(&f, &s) && f.total.score == 0 && f.ticks == 0);
}

/**
 * @brief Finish the current level with made up counters
 *
 * @param i kills, items and hundreds of points
 * @return none
 */
static void finish_with(int i) {
  s.tally = (tally_t){i, 10, i, 20, 1, 1, 100 * i}, s.tick = 60 * i;
  assert(flow_finish(&f, &s));
}

/**
 * @brief The counters of finished levels add up
 *
 * @param none
 * @return none
 */
static void test_totals(void) {
  begin(), finish_with(1), finish_with(2), finish_with(3);
  assert(f.total.kills == 6 && f.total.enemies == 30 && f.ticks == 360);
  assert(f.total.items == 6 && f.total.item_total == 60);
  assert(f.total.secrets == 3 && f.total.score == 600);
}

/**
 * @brief After level six the run is over and no level can be entered
 *
 * @param none
 * @return none
 */
static void test_end(void) {
  begin();
  for (int i = 1; i < CAMPAIGN_COUNT; ++i)
    assert(flow_finish(&f, &s) && f.level == i);
  assert(!flow_finish(&f, &s) && f.level == CAMPAIGN_COUNT);
  assert(!flow_enter(&f, &s));
}

/**
 * @brief Print the totals of a run
 *
 * @param none
 * @return none
 */
static void print_run(void) {
  const tally_t *t = &f.total;
  float seconds = (float)f.ticks * SIM_DT;
  printf("skill %d: %5.1f s, kills %d of %d, items %d of %d, score %d\n",
         f.skill, seconds, t->kills, t->enemies, t->items, t->item_total,
         t->score);
}

/**
 * @brief The bot plays a whole run without dying
 *
 * @param skill 0 easy, 1 normal, 2 hard
 * @return none
 */
static void campaign(int skill) {
  flow_new(&f, skill);
  do {
    assert(flow_enter(&f, &s)), play();
    assert(s.status == SIM_DONE);
  } while (flow_finish(&f, &s));
  print_run();
}

/**
 * @brief The campaign can be won from start to end on every difficulty
 *
 * @param none
 * @return none
 */
static void test_whole_campaign(void) {
  for (int skill = 0; skill < 3; ++skill)
    campaign(skill);
}

// Every test, in the order they run.
static void (*const TESTS[])(void) = {
    test_new,           test_carry,  test_left_behind, test_retry,
    test_death_is_free, test_totals, test_end,         test_whole_campaign};

/**
 * @brief Run every test
 *
 * @param none
 * @return 0 when all pass
 */
int main(void) {
  for (size_t i = 0; i < sizeof(TESTS) / sizeof(TESTS[0]); ++i)
    TESTS[i]();
  puts("campaign flow: all tests passed");
  return 0;
}
