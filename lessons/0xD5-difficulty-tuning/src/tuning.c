/**
 * @file tuning.c
 * @brief Comparing the three difficulties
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

#include "tuning.h"
#include "bot.h"
#include "flow.h"
#include <math.h>
#include <string.h>

// Map with the largest open floor.
#define ARENA_MAP "assets/maps/level6.json"
// Steps of one attack measurement: one minute.
#define ATTACK_STEPS 3600
// Longest try for one level in steps: ten minutes.
#define LEVEL_STEPS 36000
// First seed of the campaigns.
#define SEED 1993u

// The level in play, a second one to compare, and the player.
static sim_t sim, other;
static bot_t bot;
// Generator that goes on from level to level, so that no two runs are alike.
static rng_t chance;

/**
 * @brief Put one enemy in front of a player in the empty arena
 *
 * @param kind enemy
 * @param skill difficulty
 * @return none
 */
static void face_off(kind_t kind, int skill) {
  sim_load(&sim, ARENA_MAP, skill);
  memset(sim.ents, 0, sizeof(sim.ents));
  sim.player.pos = (Vector2){5.5f, 7.5f};
  sim.ents[0] = (ent_t){.kind = kind, .pos = {6.4f, 7.5f}, .awake = true};
  sim.ents[0].hp = KINDS[kind].hp;
}

/**
 * @brief Let the enemy act for one step and note what it did
 *
 * @param a hurt keeps the largest hit, interval counts the attacks
 * @return none
 */
static void suffer(attack_t *a) {
  float timer = sim.ents[0].timer;
  sim_tick(&sim, &(cmd_t){0});
  a->interval += sim.ents[0].timer > timer ? 1.0f : 0.0f;
  a->hurt = fmaxf(a->hurt, HEALTH_MAX - sim.player.health.hp);
  sim.player.health.hp = HEALTH_MAX;
}

attack_t tuning_attack(kind_t kind, int skill) {
  attack_t a = {0};
  face_off(kind, skill);
  for (int i = 0; i < ATTACK_STEPS; ++i)
    suffer(&a);
  a.interval = ATTACK_STEPS * SIM_DT / fmaxf(a.interval, 1.0f);
  return a;
}

/**
 * @brief Whether two things start the same
 *
 * @param a first thing
 * @param b second thing
 * @return true when kind, place and health are equal
 */
static bool same_thing(const ent_t *a, const ent_t *b) {
  return a->kind == b->kind && a->hp == b->hp && a->pos.x == b->pos.x &&
         a->pos.y == b->pos.y && a->z == b->z;
}

/**
 * @brief Whether two players start the same
 *
 * @param a first player
 * @param b second player
 * @return true when health, armor, weapon and ammunition are equal
 */
static bool same_player(const player_t *a, const player_t *b) {
  return a->health.hp == b->health.hp && a->health.armor == b->health.armor &&
         a->weapon == b->weapon &&
         memcmp(a->ammo, b->ammo, sizeof(a->ammo)) == 0;
}

/**
 * @brief Compare the start of a level on easy with another difficulty
 *
 * @param level level number from 0
 * @param skill difficulty
 * @return true when nothing differs
 */
static bool same_as_easy(int level, int skill) {
  bool same = sim_load(&sim, CAMPAIGN[level].file, 0) &&
              sim_load(&other, CAMPAIGN[level].file, skill) &&
              same_player(&sim.player, &other.player);
  for (int i = 0; i < ENT_MAX; ++i)
    same = same && same_thing(&sim.ents[i], &other.ents[i]);
  return same;
}

bool tuning_same_start(int level) {
  return same_as_easy(level, 1) && same_as_easy(level, 2);
}

/**
 * @brief Count the medkits that still lie in the level
 *
 * @param none
 * @return number of medkits
 */
static int medkits(void) {
  int n = 0;
  for (int i = 0; i < ENT_MAX; ++i)
    n += sim.ents[i].kind == K_MEDKIT;
  return n;
}

/**
 * @brief Play one step and book what the player lost
 *
 * @param r sums
 * @return none
 */
static void step(campaign_run_t *r) {
  health_t was = sim.player.health;
  cmd_t c = bot_think(&bot, &sim);
  sim_tick(&sim, &c), r->hits += (sim.events & EV_HURT) != 0;
  r->health += fmaxf(0.0f, was.hp - sim.player.health.hp);
  r->armor += fmaxf(0.0f, was.armor - sim.player.health.armor);
  r->low = fminf(r->low, sim.player.health.hp);
}

/**
 * @brief Get ready for the level that is loaded
 *
 * @param r sums, the medkits left at the end are taken off again later
 * @return none
 */
static void begin(campaign_run_t *r) {
  sim.rng = chance, memset(&bot, 0, sizeof(bot));
  r->medkits += (float)medkits();
}

/**
 * @brief Play the level that is loaded
 *
 * @param r sums
 * @return true when the exit was reached
 */
static bool play(campaign_run_t *r) {
  begin(r);
  while (sim.status == SIM_PLAYING && sim.tick < LEVEL_STEPS)
    step(r);
  chance = sim.rng, r->medkits -= (float)medkits();
  r->seconds += (float)sim.tick * SIM_DT;
  return sim.status == SIM_DONE;
}

/**
 * @brief Play one campaign to its end or to the first death
 *
 * @param r sums
 * @param skill difficulty
 * @return none
 */
static void play_campaign(campaign_run_t *r, int skill) {
  flow_t f;
  flow_new(&f, skill);
  while (flow_enter(&f, &sim) && play(r))
    flow_finish(&f, &sim);
  f.level == CAMPAIGN_COUNT ? ++r->won : ++r->lost[f.level];
}

/**
 * @brief Turn sums into averages
 *
 * @param r sums, updated
 * @param n number of campaigns
 * @return none
 */
static void average(campaign_run_t *r, float n) {
  r->seconds /= n, r->hits /= n, r->health /= n;
  r->armor /= n, r->medkits /= n;
}

campaign_run_t tuning_campaign(int skill, int runs) {
  campaign_run_t r = {.low = HEALTH_MAX};
  rng_seed(&chance, SEED);
  for (int run = 0; run < runs; ++run)
    play_campaign(&r, skill);
  return average(&r, (float)runs), r;
}
