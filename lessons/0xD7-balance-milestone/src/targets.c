/**
 * @file targets.c
 * @brief The written targets of the balance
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

#include "targets.h"
#include "bot.h"
#include "flow.h"
#include <math.h>
#include <string.h>

// Longest try for one level in steps: ten minutes.
#define LEVEL_STEPS 36000
// First seed of the campaigns, the same as in the game.
#define SEED 1993u

const target_t TARGETS[TARGET_COUNT] = {
    {"easy: campaigns won, %", 95, 100, false},
    {"normal: campaigns won, %", 90, 100, false},
    {"hard: campaigns won, %", 40, 90, false},
    {"health lost, easy / normal", 0.2f, 0.6f, false},
    {"health lost, hard / normal", 1.4f, 2.5f, false},
    {"par / time, tightest level", 1.5f, 2.5f, false},
    {"par / time, loosest level", 1.5f, 2.5f, false},
    {"enemies killed, %", 100, 100, false},
    {"secrets found, %", 100, 100, false},
    {"clicks without a round", 0, 0, false},
    {"bullets before level 6, % of the cap", 25, 75, true},
    {"boss fight, seconds", 20, 60, true},
};

// The level in play and its player.
static sim_t sim;
static bot_t bot;
// Generator that goes on from level to level, so that no two runs are alike.
static rng_t chance;

/**
 * @brief Whether the boss has noticed the player and still stands
 *
 * @param none
 * @return true while the boss fight lasts
 */
static bool boss_fight(void) {
  bool any = false;
  for (int i = 0; i < ENT_MAX; ++i)
    any |= sim.ents[i].kind == K_BOSS && sim.ents[i].awake && !sim.ents[i].dead;
  return any;
}

/**
 * @brief Play one step and book it
 *
 * @param m sums
 * @param level level number from 0
 * @return none
 */
static void step(measure_t *m, int level) {
  float health = sim.player.health.hp;
  cmd_t c = bot_think(&bot, &sim);
  sim_tick(&sim, &c);
  m->health[level] += fmaxf(0.0f, health - sim.player.health.hp);
  m->empty += (sim.events & EV_EMPTY) != 0;
  m->boss += boss_fight() ? SIM_DT : 0.0f;
}

/**
 * @brief Play the level that is loaded
 *
 * @param m sums
 * @param level level number from 0
 * @return true when the exit was reached
 */
static bool play(measure_t *m, int level) {
  sim.rng = chance, memset(&bot, 0, sizeof(bot)), ++m->played[level];
  m->bullets[level] += (float)sim.player.ammo[AMMO_BULLETS];
  while (sim.status == SIM_PLAYING && sim.tick < LEVEL_STEPS)
    step(m, level);
  m->seconds[level] += (float)sim.tick * SIM_DT, chance = sim.rng;
  return sim.status == SIM_DONE;
}

/**
 * @brief Add the counters of a finished campaign
 *
 * @param m sums
 * @param t counters of the whole campaign
 * @return none
 */
static void add(measure_t *m, const tally_t *t) {
  m->tally.kills += t->kills, m->tally.enemies += t->enemies;
  m->tally.secrets += t->secrets, m->tally.secret_total += t->secret_total;
}

/**
 * @brief Play one campaign to its end or to the first death
 *
 * @param m sums
 * @param skill difficulty
 * @return false when the first map cannot be loaded
 */
static bool play_campaign(measure_t *m, int skill) {
  flow_t f;
  flow_new(&f, skill);
  while (flow_enter(&f, &sim) && play(m, f.level))
    flow_finish(&f, &sim);
  m->won += f.level == CAMPAIGN_COUNT, add(m, &f.total);
  return sim.level.map.error == TILED_OK;
}

bool targets_measure(measure_t m[SKILLS]) {
  bool loaded = true;
  rng_seed(&chance, SEED), memset(m, 0, SKILLS * sizeof(*m));
  for (int i = 0; i < SKILLS * TARGET_RUNS; ++i)
    loaded = play_campaign(&m[i / TARGET_RUNS], i / TARGET_RUNS) && loaded;
  return loaded;
}

/**
 * @brief Percentage
 *
 * @param part part
 * @param whole whole, 0 gives 0
 * @return 0 to 100
 */
static float percent(int part, int whole) {
  return whole > 0 ? 100.0f * (float)part / (float)whole : 0.0f;
}

/**
 * @brief Health lost in one campaign, as the sum of the level averages
 *
 * A lost campaign skips levels, so the average of each level is taken first.
 *
 * @param m measurements of one difficulty
 * @return health points
 */
static float lost(const measure_t *m) {
  float sum = 0.0f;
  for (int i = 0; i < CAMPAIGN_COUNT; ++i)
    sum += m->health[i] / fmaxf(1.0f, (float)m->played[i]);
  return sum;
}

/**
 * @brief Compare the par times with the time the bot needs on normal
 *
 * @param m measurements of normal
 * @param loosest true for the largest ratio, false for the smallest
 * @return par divided by time
 */
static float par_ratio(const measure_t *m, bool loosest) {
  float best = loosest ? 0.0f : 1000.0f;
  for (int i = 0; i < CAMPAIGN_COUNT; ++i) {
    float r = (float)(CAMPAIGN[i].par * m->played[i]) / m->seconds[i];
    best = loosest ? fmaxf(best, r) : fminf(best, r);
  }
  return best;
}

/**
 * @brief Bullets carried into the last level
 *
 * @param m measurements of normal
 * @return percentage of the largest amount
 */
static float stock(const measure_t *m) {
  int last = CAMPAIGN_COUNT - 1, visits = m->played[last];
  float cap = (float)(AMMO_MAX[AMMO_BULLETS] * visits);
  return visits > 0 ? 100.0f * m->bullets[last] / cap : 0.0f;
}

/**
 * @brief Average length of the fight against the boss
 *
 * @param m measurements of normal
 * @return seconds
 */
static float fight_time(const measure_t *m) {
  return m->boss / fmaxf(1.0f, (float)m->played[CAMPAIGN_COUNT - 1]);
}

/**
 * @brief Clicks without a round on all difficulties
 *
 * @param m measurements of all difficulties
 * @return clicks
 */
static float clicks(const measure_t m[SKILLS]) {
  return (float)(m[0].empty + m[1].empty + m[2].empty);
}

/**
 * @brief Values of the targets that count something in all campaigns
 *
 * @param m measurements of all difficulties
 * @param i target index from 7
 * @return measured value
 */
static float counted(const measure_t m[SKILLS], int i) {
  if (i == 7)
    return percent(m[1].tally.kills, m[1].tally.enemies);
  if (i == 8)
    return percent(m[1].tally.secrets, m[1].tally.secret_total);
  return i == 9 ? clicks(m) : (i == 10 ? stock(&m[1]) : fight_time(&m[1]));
}

float targets_value(const measure_t m[SKILLS], int i) {
  if (i < SKILLS)
    return percent(m[i].won, TARGET_RUNS);
  if (i < 5)
    return lost(&m[i == 3 ? 0 : 2]) / fmaxf(lost(&m[1]), 1.0f);
  return i < 7 ? par_ratio(&m[1], i == 6) : counted(m, i);
}

bool targets_met(int i, float value) {
  return value >= TARGETS[i].min && value <= TARGETS[i].max;
}
