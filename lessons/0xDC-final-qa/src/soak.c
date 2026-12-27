/**
 * @file soak.c
 * @brief Random input and the rules that must always hold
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

#include "soak.h"
#include <math.h>
#include <stddef.h>

// Longest time one group of keys is held, in steps.
#define HOLD_MAX 60
// Fastest turn per step in radians.
#define TURN_MAX 0.15f
// How far a thing may sink into the floor or the ceiling by rounding.
#define SLACK 0.001f

/**
 * @brief A question about a level
 */
typedef bool (*rule_fn)(const sim_t *s);

/**
 * @brief A rule and its text
 */
typedef struct {
  const char *text; // What went wrong when the rule is broken.
  rule_fn holds;    // True when all is well.
} rule_t;

void soak_hands(hands_t *h, unsigned seed) {
  *h = (hands_t){0};
  rng_seed(&h->rng, seed);
}

/**
 * @brief Random number between -1 and 1
 *
 * @param h hands
 * @return number
 */
static float any(hands_t *h) { return rng_float(&h->rng) * 2.0f - 1.0f; }

/**
 * @brief Press other keys
 *
 * @param h hands
 * @return none
 */
static void press(hands_t *h) {
  h->left = rng_range(&h->rng, 1, HOLD_MAX);
  h->command.forward = (float)rng_range(&h->rng, -1, 1);
  h->command.strafe = (float)rng_range(&h->rng, -1, 1);
  h->command.turn = any(h) * TURN_MAX, h->command.tilt = any(h) * TURN_MAX;
  h->command.fire = rng_range(&h->rng, 0, 2) == 0;
  h->command.weapon = rng_range(&h->rng, -1, WEAPON_COUNT + 1);
}

cmd_t soak_command(hands_t *h) {
  if (--h->left < 0)
    press(h);
  h->command.use = rng_range(&h->rng, 0, 9) == 0;
  return h->command;
}

/**
 * @brief Whether every number of the player is a real number
 *
 * @param s simulation
 * @return true when none is infinite or undefined
 */
static bool finite_player(const sim_t *s) {
  const player_t *p = &s->player;
  return isfinite(p->pos.x) && isfinite(p->pos.y) && isfinite(p->z) &&
         isfinite(p->vz) && isfinite(p->yaw) && isfinite(p->pitch) &&
         isfinite(p->cooldown);
}

/**
 * @brief Whether every number of every thing is a real number
 *
 * @param s simulation
 * @return true when none is infinite or undefined
 */
static bool finite_things(const sim_t *s) {
  for (const ent_t *e = s->ents; e < s->ents + ENT_MAX; ++e)
    if (!isfinite(e->pos.x + e->pos.y + e->z + e->hp + e->timer + e->wind) ||
        !isfinite(e->vel.x + e->vel.y + e->vel.z))
      return false;
  return true;
}

/**
 * @brief Whether all four corners of a body are over open cells
 *
 * @param s simulation
 * @param p center
 * @param r half width
 * @return false inside a wall and outside the map
 */
static bool in_open(const sim_t *s, Vector2 p, float r) {
  bool touched[DEF_MAX] = {false};
  level_mark(&s->level, p, r, touched);
  return !touched[0];
}

/**
 * @brief Whether the player is on the map and in no wall
 *
 * @param s simulation
 * @return true when all is well
 */
static bool player_open(const sim_t *s) {
  return in_open(s, s->player.pos, PLAYER_RADIUS);
}

/**
 * @brief Whether every living enemy is in no wall
 *
 * @param s simulation
 * @return true when all is well
 */
static bool enemies_open(const sim_t *s) {
  for (const ent_t *e = s->ents; e < s->ents + ENT_MAX; ++e)
    if (kind_is_enemy(e->kind) && !in_open(s, e->pos, PLAYER_RADIUS))
      return false;
  return true;
}

/**
 * @brief Whether the player has room between floor and ceiling
 *
 * @param s simulation
 * @return false when a door or a lift squeezes the body
 */
static bool player_room(const sim_t *s) {
  return level_fits(&s->level, s->player.pos, s->player.z, PLAYER_RADIUS,
                    PLAYER_HEIGHT - SLACK);
}

/**
 * @brief Whether health and armor are between 0 and their caps
 *
 * @param s simulation
 * @return true when all is well
 */
static bool health_range(const sim_t *s) {
  const health_t *h = &s->player.health;
  return h->hp >= 0.0f && h->hp <= HEALTH_MAX && h->armor >= 0.0f &&
         h->armor <= ARMOR_MAX;
}

/**
 * @brief Whether the player is dead exactly when no health is left
 *
 * @param s simulation
 * @return true when all is well
 */
static bool death_right(const sim_t *s) {
  return (s->status == SIM_DEAD) == (s->player.health.hp <= 0.0f);
}

/**
 * @brief Whether ammunition is between 0 and its caps
 *
 * @param s simulation
 * @return true when all is well
 */
static bool ammo_range(const sim_t *s) {
  for (int i = 0; i < AMMO_COUNT; ++i)
    if (s->player.ammo[i] < 0 || s->player.ammo[i] > AMMO_MAX[i])
      return false;
  return true;
}

/**
 * @brief Whether the weapon in hand exists and belongs to the player
 *
 * @param s simulation
 * @return true when all is well
 */
static bool weapon_owned(const sim_t *s) {
  int w = s->player.weapon;
  return w >= 0 && w < WEAPON_COUNT && s->player.owned[w];
}

/**
 * @brief Count the things of the level that are still there
 *
 * @param s simulation
 * @param is question about a kind
 * @return items on the floor, or enemies alive
 */
static int left(const sim_t *s, int (*is)(kind_t k)) {
  int n = 0;
  for (const ent_t *e = s->ents; e < s->ents + ENT_MAX; ++e)
    n += is(e->kind) && !e->dead;
  return n;
}

/**
 * @brief Whether every enemy is either alive or counted as killed
 *
 * @param s simulation
 * @return true when none was lost or counted twice
 */
static bool kills_right(const sim_t *s) {
  return s->tally.kills + left(s, kind_is_enemy) == s->tally.enemies;
}

/**
 * @brief Whether every item is either there or counted as taken
 *
 * @param s simulation
 * @return true when none was lost or counted twice
 */
static bool items_right(const sim_t *s) {
  return s->tally.items + left(s, kind_is_item) == s->tally.item_total;
}

/**
 * @brief Whether no more secrets are found than exist
 *
 * @param s simulation
 * @return true when all is well
 */
static bool secrets_right(const sim_t *s) {
  return s->tally.secrets >= 0 && s->tally.secrets <= s->tally.secret_total;
}

// Every rule. Numbers come first, because the others calculate with them.
static const rule_t RULES[] = {
    {"a number of the player is not finite", finite_player},
    {"a number of a thing is not finite", finite_things},
    {"the player is in a wall", player_open},
    {"an enemy is in a wall", enemies_open},
    {"the player is squeezed", player_room},
    {"health or armor is out of range", health_range},
    {"dead and alive are mixed up", death_right},
    {"ammunition is out of range", ammo_range},
    {"the weapon in hand is not owned", weapon_owned},
    {"the kills do not add up", kills_right},
    {"the items do not add up", items_right},
    {"too many secrets were found", secrets_right}};

const char *soak_broken(const sim_t *s) {
  for (size_t i = 0; i < sizeof(RULES) / sizeof(RULES[0]); ++i)
    if (!RULES[i].holds(s))
      return RULES[i].text;
  return NULL;
}
