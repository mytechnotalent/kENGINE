/**
 * @file supply.c
 * @brief Comparing ammunition found and needed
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

#include "supply.h"
#include "bot.h"
#include "flow.h"
#include <string.h>

// Longest try for one level in steps: ten minutes.
#define LEVEL_STEPS 36000

// Damage of one round if everything hits: pistol, shotgun, launcher.
static const weapon_id_t BEST[AMMO_COUNT] = {WEAPON_PISTOL, WEAPON_SHOTGUN,
                                             WEAPON_LAUNCHER};
// The level in play and its player.
static sim_t sim;
static bot_t bot;

/**
 * @brief Kind of ammunition inside an item
 *
 * @param k item kind
 * @return ammunition, AMMO_COUNT when the item holds none
 */
static ammo_t inside(kind_t k) {
  if (k >= K_BULLETS && k <= K_ROCKETS)
    return (ammo_t)(k - K_BULLETS);
  if (k >= K_SHOTGUN && k <= K_LAUNCHER)
    return WEAPONS[WEAPON_SHOTGUN + k - K_SHOTGUN].ammo;
  return AMMO_COUNT;
}

/**
 * @brief Count one thing of the level as demand or as supply
 *
 * @param s counters
 * @param e thing
 * @return none
 */
static void survey_one(supply_t *s, const ent_t *e) {
  ammo_t a = inside(e->kind);
  s->need += kind_is_enemy(e->kind) ? e->hp : 0.0f;
  if (a < AMMO_COUNT)
    s->ammo[a].placed += KINDS[e->kind].amount;
}

/**
 * @brief Book the rounds at the entrance and the damage on offer
 *
 * @param s counters, placed is known already
 * @param a ammunition
 * @return none
 */
static void take_stock(supply_t *s, int a) {
  const weapon_def_t *w = &WEAPONS[BEST[a]];
  s->ammo[a].start = sim.player.ammo[a];
  int pellets = (s->ammo[a].start + s->ammo[a].placed) * w->pellets;
  s->have += (float)pellets * w->damage;
}

/**
 * @brief Count what the level asks for and what it offers
 *
 * @param s counters, all zero before
 * @return none
 */
static void survey(supply_t *s) {
  for (int i = 0; i < ENT_MAX; ++i)
    survey_one(s, &sim.ents[i]);
  for (int a = 0; a < AMMO_COUNT; ++a)
    take_stock(s, a);
}

/**
 * @brief Book the rounds that came and went in one step
 *
 * A fired round is known from the event, so the rest of the change was found.
 *
 * @param s counters
 * @param before rounds before the step
 * @return none
 */
static void book(supply_t *s, const int before[AMMO_COUNT]) {
  rounds_t *hand = &s->ammo[WEAPONS[sim.player.weapon].ammo];
  if (sim.events & EV_SHOT)
    ++hand->used, ++hand->found;
  for (int a = 0; a < AMMO_COUNT; ++a)
    s->ammo[a].found += sim.player.ammo[a] - before[a];
  s->empty += (sim.events & EV_EMPTY) != 0;
}

/**
 * @brief Play one step
 *
 * @param s counters
 * @return none
 */
static void step(supply_t *s) {
  int before[AMMO_COUNT];
  memcpy(before, sim.player.ammo, sizeof(before));
  cmd_t c = bot_think(&bot, &sim);
  sim_tick(&sim, &c), book(s, before);
}

/**
 * @brief Play one level that is already loaded
 *
 * @param s counters to fill
 * @return none
 */
static void play(supply_t *s) {
  memset(s, 0, sizeof(*s)), memset(&bot, 0, sizeof(bot)), survey(s);
  while (sim.status == SIM_PLAYING && sim.tick < LEVEL_STEPS)
    step(s);
  for (int a = 0; a < AMMO_COUNT; ++a)
    s->ammo[a].left = sim.player.ammo[a];
  s->done = sim.status == SIM_DONE;
}

/**
 * @brief Load the next level
 *
 * @param f run
 * @param fresh true takes away what was carried
 * @return false when the campaign is over
 */
static bool enter(flow_t *f, bool fresh) {
  f->carrying = f->carrying && !fresh;
  return flow_enter(f, &sim);
}

bool supply_campaign(int skill, bool fresh, supply_t out[CAMPAIGN_COUNT]) {
  flow_t f;
  bool all = true;
  for (flow_new(&f, skill); enter(&f, fresh); flow_finish(&f, &sim))
    play(&out[f.level]), all = all && out[f.level].done;
  return all && f.level == CAMPAIGN_COUNT;
}

float supply_cover(const rounds_t *r) {
  return r->used > 0 ? (float)(r->start + r->placed) / (float)r->used : 0.0f;
}
