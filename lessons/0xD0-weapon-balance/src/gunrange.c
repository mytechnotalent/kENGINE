/**
 * @file gunrange.c
 * @brief Measuring weapons on a firing range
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

#include "gunrange.h"
#include "bot.h"
#include <string.h>

// Map with the largest open floor.
#define RANGE_MAP "assets/maps/level6.json"
// Steps to turn toward the target, and to let the last shot land.
#define AIM_STEPS 120
// Steps of one rate measurement: ten seconds.
#define RATE_STEPS 600
// Longest time for one kill: two minutes.
#define KILL_STEPS 7200
// Health of a target that never falls.
#define ENDLESS 100000.0f
// Rounds of each kind, more than any measurement uses.
#define PLENTY 10000
// Keeps a held enemy from attacking.
#define NEVER 1000.0f
// First seed of every measurement, the same as in the game.
#define SEED 1993u

const float RANGE_AT[RANGE_COUNT] = {2.0f, 5.0f, 9.0f, 14.0f};

// Where the player stands; the floor to the right is flat and free.
static const Vector2 STAND = {5.5f, 7.5f};
// The empty range, the copy in use, and the player.
static sim_t range, sim;
static bot_t bot;
// Generator that goes on from run to run, so that no two runs are alike.
static rng_t chance;

bool range_open(void) {
  bool loaded = sim_load(&range, RANGE_MAP, 1);
  memset(range.ents, 0, sizeof(range.ents));
  for (int w = 0; w < WEAPON_COUNT; ++w)
    range.player.owned[w] = true, range.player.ammo[WEAPONS[w].ammo] = PLENTY;
  range.player.pos = STAND;
  return loaded;
}

/**
 * @brief Put the target back and keep it calm
 *
 * @param at place of the target
 * @return none
 */
static void hold(Vector2 at) {
  ent_t *e = &sim.ents[0];
  e->pos = at, e->awake = false, e->wind = 0.0f, e->timer = NEVER;
}

/**
 * @brief Let the bot aim for one step, with a fixed weapon and still feet
 *
 * @param weapon weapon_id_t
 * @param fire false keeps the finger off the trigger
 * @return true when a shot was fired
 */
static bool step(int weapon, bool fire) {
  Vector2 at = sim.ents[0].pos;
  cmd_t c = bot_think(&bot, &sim);
  c.weapon = weapon + 1, c.fire = c.fire && fire;
  c.forward = 0.0f, c.strafe = 0.0f;
  sim_tick(&sim, &c), hold(at);
  return (sim.events & EV_SHOT) != 0;
}

/**
 * @brief Start a measurement: one target, a seed, and time to aim
 *
 * @param weapon weapon_id_t
 * @param target enemy with its health and its distance in pos.x
 * @return none
 */
static void prepare(int weapon, ent_t target) {
  sim = range, sim.rng = chance, memset(&bot, 0, sizeof(bot));
  target.pos = (Vector2){STAND.x + target.pos.x, STAND.y};
  sim.ents[0] = target, hold(target.pos);
  for (int i = 0; i < AIM_STEPS; ++i)
    step(weapon, false);
}

/**
 * @brief Turn counted shots and lost health into rates
 *
 * @param w weapon
 * @param shots shots fired
 * @param lost health the target lost
 * @return rates
 */
static range_rate_t rates(const weapon_def_t *w, int shots, float lost) {
  float full = w->damage * (float)w->pellets, n = shots > 0 ? (float)shots : 1;
  return (range_rate_t){full / w->cooldown, lost / (RATE_STEPS * SIM_DT),
                        lost / n, lost / n / full};
}

/**
 * @brief Hold the trigger for ten seconds, then wait for the last shot to land
 *
 * @param weapon weapon_id_t
 * @return shots fired
 */
static int burst(int weapon) {
  int shots = 0;
  for (int i = 0; i < RATE_STEPS; ++i)
    shots += step(weapon, true);
  for (int i = 0; i < AIM_STEPS; ++i)
    step(weapon, false);
  return shots;
}

range_rate_t range_rate(int weapon, kind_t kind, float distance) {
  ent_t e = {.kind = kind, .pos = {distance, 0}, .hp = ENDLESS};
  rng_seed(&chance, SEED), prepare(weapon, e);
  int shots = burst(weapon);
  return rates(&WEAPONS[weapon], shots, ENDLESS - sim.ents[0].hp);
}

/**
 * @brief Fire until the target falls and add the run to the sums
 *
 * The clock starts with the first shot. The next run goes on with the random
 * numbers where this one stopped.
 *
 * @param weapon weapon_id_t
 * @param sum sums over the runs
 * @return none
 */
static void shoot_down(int weapon, range_kill_t *sum) {
  int shots = 0, steps = 0;
  for (; steps < KILL_STEPS && !sim.ents[0].dead; steps += shots > 0)
    shots += step(weapon, true);
  sum->shots += (float)shots / RANGE_RUNS;
  sum->seconds += (float)steps * SIM_DT / RANGE_RUNS;
  sum->kills += sim.ents[0].dead, chance = sim.rng;
}

range_kill_t range_kill(int weapon, kind_t kind, float distance) {
  range_kill_t sum = {0};
  ent_t e = {.kind = kind, .pos = {distance, 0}, .hp = KINDS[kind].hp};
  rng_seed(&chance, SEED);
  for (int run = 0; run < RANGE_RUNS; ++run)
    prepare(weapon, e), shoot_down(weapon, &sum);
  return sum;
}
