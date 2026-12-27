/**
 * @file level_six_test.c
 * @brief Tests for the boss and the last exit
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
#include "enemy.h"
#include "raymath.h"
#include "shot.h"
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
 * @brief Start the level of this lesson
 *
 * @param none
 * @return none
 */
static void begin(void) { assert(sim_load(&s, CAMPAIGN[5].file, 1)); }

/**
 * @brief Run some steps with the same command, using only in the first one
 *
 * @param c command
 * @param steps steps
 * @return none
 */
static void run(cmd_t c, int steps) {
  for (int i = 0; i < steps; ++i, c.use = false)
    sim_tick(&s, &c);
}

/**
 * @brief Put the player somewhere, standing on the floor
 *
 * @param x position to the right
 * @param y position downward
 * @param yaw view direction
 * @return none
 */
static void put(float x, float y, float yaw) {
  s.player.pos = (Vector2){x, y}, s.player.yaw = yaw;
  s.player.z = level_floor(&s.level, s.player.pos, PLAYER_RADIUS);
}

/**
 * @brief The boss of the level
 *
 * @param none
 * @return the boss
 */
static ent_t *boss(void) {
  for (int i = 0; i < ENT_MAX; ++i)
    if (s.ents[i].kind == K_BOSS)
      return &s.ents[i];
  assert(0);
  return NULL;
}

/**
 * @brief Remove everything but the boss
 *
 * @param none
 * @return the boss
 */
static ent_t *duel(void) {
  begin();
  for (int i = 0; i < ENT_MAX; ++i)
    if (s.ents[i].kind != K_BOSS)
      s.ents[i].kind = K_NONE;
  return boss();
}

/**
 * @brief The boss is alone in his rank, with 900 health and 5000 points
 *
 * @param none
 * @return none
 */
static void test_boss(void) {
  begin();
  assert(boss()->hp == 900.0f && !boss()->awake);
  assert(s.tally.enemies == 4 && s.tally.secret_total == 0);
  shot_hurt(&s, (int)(boss() - s.ents), 900.0f);
  assert(boss()->dead && s.tally.score == 5000);
}

/**
 * @brief Stand in the gate room with the boss far away
 *
 * @param none
 * @return the boss
 */
static ent_t *at_exit(void) {
  ent_t *b = duel();
  put(16.5f, 2.5f, 0.0f), b->pos = (Vector2){5.5f, 7.5f};
  run((cmd_t){.use = true}, 1);
  return b;
}

/**
 * @brief While the boss lives the exit answers with a message
 *
 * @param none
 * @return none
 */
static void test_exit_denied(void) {
  at_exit();
  assert(s.status == SIM_PLAYING && s.events & EV_DENIED);
  assert(strcmp(s.message, "The Warden still stands") == 0);
}

/**
 * @brief The exit stays locked while the boss lives and opens afterwards
 *
 * @param none
 * @return none
 */
static void test_exit_locked(void) {
  ent_t *b = at_exit();
  run((cmd_t){.forward = 1.0f}, SECOND);
  assert(s.status == SIM_PLAYING && s.player.pos.y < 1.5f);
  shot_hurt(&s, (int)(b - s.ents), 900.0f);
  run((cmd_t){.forward = -1.0f}, SECOND);
  assert(s.status == SIM_DONE);
}

/**
 * @brief Count the fireballs in the air
 *
 * @param none
 * @return number of fireballs
 */
static int fireballs(void) {
  int n = 0;
  for (int i = 0; i < ENT_MAX; ++i)
    n += s.ents[i].kind == K_FIREBALL;
  return n;
}

/**
 * @brief Fireballs in the air right after the first attack of the boss
 *
 * @param hp health of the boss
 * @return number of fireballs
 */
static int volley(float hp) {
  ent_t *b = duel();
  put(16.5f, 20.5f, 0.0f), b->hp = hp;
  for (int i = 0; i < 2 * SECOND && fireballs() == 0; ++i)
    run((cmd_t){0}, 1);
  return fireballs();
}

/**
 * @brief Above half his health he throws one fireball, below it three
 *
 * @param none
 * @return none
 */
static void test_angry(void) {
  assert(volley(900.0f) == 1 && volley(451.0f) == 1);
  assert(volley(450.0f) == 3 && volley(10.0f) == 3);
}

/**
 * @brief A pillar between you and the boss stops his fireballs
 *
 * @param none
 * @return none
 */
static void test_pillar(void) {
  ent_t *b = duel();
  put(10.0f, 22.5f, 0.0f), b->pos = (Vector2){10.0f, 17.5f};
  assert(!level_sees(&s.level, sim_eye(&s), (Vector3){10.0f, 2.1f, 17.5f}));
  run((cmd_t){0}, SECOND / 2);
  assert(!b->awake && s.player.health.hp == HEALTH_MAX);
}

/**
 * @brief Rockets one thing in the armory gives
 *
 * @param e thing
 * @return rockets
 */
static int rockets_in(const ent_t *e) {
  bool gives = e->kind == K_ROCKETS || e->kind == K_LAUNCHER;
  return gives && e->pos.y > 26.0f ? KINDS[e->kind].amount : 0;
}

/**
 * @brief The armory holds 14 rockets, and ten of them would be enough
 *
 * @param none
 * @return none
 */
static void test_armory(void) {
  int rockets = 0;
  begin();
  for (const ent_t *e = s.ents; e < s.ents + ENT_MAX; ++e)
    rockets += rockets_in(e);
  assert(rockets == 14);
  assert(10.0f * WEAPONS[WEAPON_LAUNCHER].damage >= boss()->hp);
}

/**
 * @brief Bot beats the level on one difficulty
 *
 * @param skill 0 easy, 1 normal, 2 hard
 * @return none
 */
static void win(int skill) {
  assert(sim_load(&s, CAMPAIGN[5].file, skill));
  float seconds = (float)play() * SIM_DT, hp = ceilf(s.player.health.hp);
  assert(s.status == SIM_DONE && boss()->dead);
  printf("skill %d: %.1f s, health %.0f, rockets left %d\n", skill, seconds, hp,
         s.player.ammo[AMMO_ROCKETS]);
}

/**
 * @brief The bot beats the boss on all three difficulties
 *
 * @param none
 * @return none
 */
static void test_bot_wins(void) { win(0), win(1), win(2); }

// Every test, in the order they run.
static void (*const TESTS[])(void) = {
    test_boss,   test_exit_denied, test_exit_locked, test_angry,
    test_pillar, test_armory,      test_bot_wins};

/**
 * @brief Run every test
 *
 * @param none
 * @return 0 when all pass
 */
int main(void) {
  for (size_t i = 0; i < sizeof(TESTS) / sizeof(TESTS[0]); ++i)
    TESTS[i]();
  puts("level six: all tests passed");
  return 0;
}
