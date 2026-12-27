/**
 * @file boss.c
 * @brief The boss phase machine
 * @author Kevin Thomas
 * @date 2026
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
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER
 * DEALINGS IN THE SOFTWARE.
 */

#include "boss.h"
#include "raymath.h"
#include <math.h>

// Phase thresholds as fractions of max health.
#define P2 0.66f
#define P3 0.33f
// Seconds the boss stands still after a phase change.
#define STAGGER 1.0f

// Phase table: speed, reach, wind-up, cooldown, strike.
const phase_stats_t PHASE_STATS[PHASE_DEAD] = {
    {40.0f, 350.0f, 0.9f, 1.5f, STRIKE_SHOT},
    {70.0f, 300.0f, 0.6f, 1.2f, STRIKE_FAN},
    {130.0f, 70.0f, 0.4f, 0.6f, STRIKE_MELEE},
};

void boss_init(boss_t *b, Vector2 pos, float hp) {
  *b = (boss_t){pos, hp, hp, PHASE_ONE, 0.0f, 0.0f, 0.0f, false};
}

float boss_dist(Vector2 a, Vector2 b) { return Vector2Distance(a, b); }

/**
 * @brief Phase for a health fraction
 *
 * @param frac health over max health
 * @return phase
 */
static phase_t phase_for(float frac) {
  if (frac > P2)
    return PHASE_ONE;
  if (frac > P3)
    return PHASE_TWO;
  return PHASE_THREE;
}

/**
 * @brief Enter a phase, dropping any attack in progress
 *
 * @param b boss
 * @param next phase to enter
 * @return none
 */
static void enter_phase(boss_t *b, phase_t next) {
  b->phase = next;
  b->stagger = STAGGER;
  b->cooldown = 0.0f;
  b->telegraph = false;
}

/**
 * @brief Move to a later phase when health crossed a threshold
 *
 * @param b boss
 * @return none
 */
static void advance_phase(boss_t *b) {
  phase_t next = b->hp > 0.0f ? phase_for(b->hp / b->max_hp) : PHASE_DEAD;
  if (next > b->phase)
    enter_phase(b, next);
}

void boss_hurt(boss_t *b, float amount) {
  if (b->phase == PHASE_DEAD || amount <= 0.0f)
    return;
  b->hp = fmaxf(0.0f, b->hp - amount);
  advance_phase(b);
}

/**
 * @brief Start the warning before an attack
 *
 * @param b boss
 * @return none
 */
static void start_windup(boss_t *b) {
  b->telegraph = true;
  b->windup = PHASE_STATS[b->phase].windup;
}

/**
 * @brief Finish the attack once the warning is over
 *
 * @param b boss
 * @param player player position
 * @return the strike, none when a melee swing misses
 */
static strike_t land(boss_t *b, Vector2 player) {
  const phase_stats_t *s = &PHASE_STATS[b->phase];
  b->telegraph = false;
  b->cooldown = s->cooldown;
  bool missed = boss_dist(b->pos, player) > s->reach;
  return s->strike == STRIKE_MELEE && missed ? STRIKE_NONE : s->strike;
}

/**
 * @brief Count down the warning
 *
 * @param b boss
 * @param player player position
 * @param dt seconds
 * @return the strike when the warning ends
 */
static strike_t wind_up(boss_t *b, Vector2 player, float dt) {
  b->windup -= dt;
  return b->windup <= 0.0f ? land(b, player) : STRIKE_NONE;
}

/**
 * @brief Walk closer, or start an attack in reach
 *
 * @param b boss
 * @param player player position
 * @param dt seconds
 * @return none
 */
static void hunt(boss_t *b, Vector2 player, float dt) {
  const phase_stats_t *s = &PHASE_STATS[b->phase];
  b->cooldown = fmaxf(0.0f, b->cooldown - dt);
  if (boss_dist(b->pos, player) > s->reach)
    b->pos = Vector2MoveTowards(b->pos, player, s->speed * dt);
  else if (b->cooldown <= 0.0f)
    start_windup(b);
}

/**
 * @brief Whether the boss is dead or still staggering
 *
 * @param b boss
 * @param dt seconds
 * @return true when it does nothing in this update
 */
static bool held(boss_t *b, float dt) {
  if (b->phase == PHASE_DEAD)
    return true;
  b->stagger = fmaxf(0.0f, b->stagger - dt);
  return b->stagger > 0.0f;
}

strike_t boss_update(boss_t *b, Vector2 player, float dt) {
  if (held(b, dt))
    return STRIKE_NONE;
  if (b->telegraph)
    return wind_up(b, player, dt);
  hunt(b, player, dt);
  return STRIKE_NONE;
}

bool boss_dead(const boss_t *b) { return b->phase == PHASE_DEAD; }

bool boss_telegraph(const boss_t *b) { return b->telegraph; }
