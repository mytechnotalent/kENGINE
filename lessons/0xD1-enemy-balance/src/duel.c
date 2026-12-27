/**
 * @file duel.c
 * @brief Measuring what an enemy costs the player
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

#include "duel.h"
#include "bot.h"
#include "raymath.h"
#include <math.h>
#include <string.h>

// Map with the largest open floor.
#define DUEL_MAP "assets/maps/level6.json"
// Longest fight in steps: two minutes.
#define DUEL_STEPS 7200
// Longer than any distance in the arena.
#define FAR 1000.0f
// Rounds of each kind, more than any fight uses.
#define PLENTY 10000
// First seed of every measurement, the same as in the game.
#define SEED 1993u

const Vector2 DUEL_HERE = {4.7f, 19.5f};
const Vector2 DUEL_MIN = {4.8f, 9.5f}, DUEL_MAX = {7.8f, 14.5f};

// The empty arena, the copy in use, and the player.
static sim_t arena, sim;
static bot_t bot;
// Generator of a fight, which goes on from fight to fight, and generator of
// the starting places, which are the same list for every enemy.
static rng_t chance, places;

bool duel_open(void) {
  bool loaded = sim_load(&arena, DUEL_MAP, 1);
  memset(arena.ents, 0, sizeof(arena.ents));
  arena.player.pos = DUEL_HERE, arena.player.yaw = 0.0f;
  for (int a = 0; a < AMMO_COUNT; ++a)
    arena.player.ammo[a] = PLENTY;
  return loaded;
}

/**
 * @brief Next starting place of the enemy
 *
 * @param none
 * @return point between DUEL_MIN and DUEL_MAX
 */
static Vector2 next_place(void) {
  float x = rng_float(&places), y = rng_float(&places);
  return (Vector2){DUEL_MIN.x + x * (DUEL_MAX.x - DUEL_MIN.x),
                   DUEL_MIN.y + y * (DUEL_MAX.y - DUEL_MIN.y)};
}

/**
 * @brief Set up one fight
 *
 * @param kind enemy
 * @param skill difficulty
 * @param kit weapons
 * @return none
 */
static void prepare(kind_t kind, int skill, kit_t kit) {
  sim = arena, memset(&bot, 0, sizeof(bot));
  sim.skill = skill, sim.rng = chance;
  for (int w = WEAPON_SHOTGUN; w < WEAPON_COUNT; ++w)
    sim.player.owned[w] = kit == KIT_ALL;
  sim.ents[0] = (ent_t){.kind = kind, .hp = KINDS[kind].hp, .awake = true};
  sim.ents[0].pos = next_place();
}

/**
 * @brief Whether the enemy or one of its fireballs can still hurt
 *
 * @param none
 * @return true while the fight goes on
 */
static bool danger(void) {
  bool any = !sim.ents[0].dead;
  for (int i = 1; i < ENT_MAX; ++i)
    any |= sim.ents[i].kind == K_FIREBALL;
  return any;
}

/**
 * @brief Shorter of a distance and the gap between the two fighters
 *
 * @param closest shortest gap so far
 * @return shortest gap
 */
static float gap(float closest) {
  return fminf(closest, Vector2Distance(sim.player.pos, sim.ents[0].pos));
}

/**
 * @brief Play one step and give lost health back
 *
 * @param d sums of this fight
 * @return none
 */
static void step(duel_t *d) {
  cmd_t c = bot_think(&bot, &sim);
  sim_tick(&sim, &c);
  d->cost += HEALTH_MAX - sim.player.health.hp;
  d->hits += (sim.events & EV_HURT) != 0;
  sim.player.health.hp = HEALTH_MAX, d->closest = gap(d->closest);
}

/**
 * @brief Play one fight to its end
 *
 * @param none
 * @return sums of this fight
 */
static duel_t one_fight(void) {
  duel_t d = {.closest = FAR};
  while (sim.tick < DUEL_STEPS && danger())
    step(&d);
  d.seconds = (float)sim.tick * SIM_DT, d.wins = sim.ents[0].dead;
  return chance = sim.rng, d;
}

/**
 * @brief Add one fight to the averages
 *
 * @param sum averages so far
 * @param d one fight
 * @return none
 */
static void add(duel_t *sum, duel_t d) {
  sum->cost += d.cost / DUEL_RUNS, sum->hits += d.hits / DUEL_RUNS;
  sum->seconds += d.seconds / DUEL_RUNS, sum->wins += d.wins;
  sum->worst = fmaxf(sum->worst, d.cost);
  sum->closest = fminf(sum->closest, d.closest);
}

duel_t duel_fight(kind_t kind, int skill, kit_t kit) {
  duel_t sum = {.closest = FAR};
  rng_seed(&chance, SEED), rng_seed(&places, SEED);
  for (int run = 0; run < DUEL_RUNS; ++run)
    prepare(kind, skill, kit), add(&sum, one_fight());
  return sum;
}
