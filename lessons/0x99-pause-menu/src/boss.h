/**
 * @file boss.h
 * @brief Header for the boss phase machine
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

#ifndef BOSS_H
#define BOSS_H

#include "raylib.h"
#include <stdbool.h>

/**
 * @brief Phases of the boss
 */
typedef enum {
  PHASE_ONE,   // Slow, single shot.
  PHASE_TWO,   // Fast, three shots.
  PHASE_THREE, // Enraged, melee.
  PHASE_DEAD,  // Defeated.
  PHASE_COUNT, // Number of phases.
} phase_t;

/**
 * @brief What the boss did in one update
 */
typedef enum {
  STRIKE_NONE,  // Nothing landed.
  STRIKE_SHOT,  // One shot fired.
  STRIKE_FAN,   // Three shots fired.
  STRIKE_MELEE, // A close hit landed.
} strike_t;

/**
 * @brief The numbers and the attack of one phase
 */
typedef struct {
  float speed;     // Pixels per second.
  float reach;     // Distance at which an attack starts.
  float windup;    // Seconds of warning before the strike.
  float cooldown;  // Seconds between two attacks.
  strike_t strike; // What the attack does.
} phase_stats_t;

/**
 * @brief A boss with phases
 */
typedef struct {
  Vector2 pos;    // Position.
  float hp;       // Health.
  float max_hp;   // Starting health.
  phase_t phase;  // Current phase.
  float stagger;  // Seconds left standing after a phase change.
  float cooldown; // Seconds until the next attack may start.
  float windup;   // Seconds of warning left.
  bool telegraph; // Warning of an attack right now.
} boss_t;

/**
 * @brief One row per living phase
 */
extern const phase_stats_t PHASE_STATS[PHASE_DEAD];

/**
 * @brief Start the boss at phase one
 *
 * @param b boss
 * @param pos position
 * @param hp starting health
 * @return none
 */
void boss_init(boss_t *b, Vector2 pos, float hp);

/**
 * @brief Distance between two points
 *
 * @param a first
 * @param b second
 * @return distance
 */
float boss_dist(Vector2 a, Vector2 b);

/**
 * @brief Damage the boss and advance the phase
 *
 * @param b boss
 * @param amount damage, ignored unless positive
 * @return none
 */
void boss_hurt(boss_t *b, float amount);

/**
 * @brief Advance the boss: stagger, warn, strike or walk
 *
 * @param b boss
 * @param player player position
 * @param dt seconds since the last update
 * @return the strike that landed in this update
 */
strike_t boss_update(boss_t *b, Vector2 player, float dt);

/**
 * @brief Whether the boss is dead
 *
 * @param b boss
 * @return true when dead
 */
bool boss_dead(const boss_t *b);

/**
 * @brief Whether the boss is warning of an attack
 *
 * @param b boss
 * @return true during the wind-up
 */
bool boss_telegraph(const boss_t *b);

#endif // BOSS_H
