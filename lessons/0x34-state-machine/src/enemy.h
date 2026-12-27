/**
 * @file enemy.h
 * @brief An enemy that idles, chases, attacks and dies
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
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS
 * IN THE SOFTWARE.
 */

#ifndef ENEMY_H
#define ENEMY_H

#include "fsm.h"
#include "raylib.h"

/**
 * @brief Enemy states
 */
typedef enum {
  AI_IDLE,   // Waiting for sight.
  AI_CHASE,  // Moving toward the player.
  AI_ATTACK, // In range.
  AI_DEAD,   // Gone.
  AI_COUNT,  // Number of states.
} ai_state_t;

/**
 * @brief Events computed from the world each frame
 */
typedef enum {
  EV_SEE,   // The player is within sight.
  EV_LOST,  // The player is out of sight.
  EV_NEAR,  // The player is within attack range.
  EV_FAR,   // The player is out of attack range.
  EV_DIE,   // Check whether health reached zero.
  EV_COUNT, // Number of events.
} ai_event_t;

/**
 * @brief What the enemy knows
 */
typedef struct {
  Vector2 player; // Player center.
  Vector2 enemy;  // Enemy center.
  float sight;    // Sight radius.
  float range;    // Attack radius.
  int hp;         // Enemy health.
  float flash;    // Seconds spent attacking.
} ai_ctx_t;

/**
 * @brief Fill a machine with the enemy's transition table
 *
 * @param f machine
 * @param ctx enemy context, borrowed by the guards
 * @return none
 */
void enemy_build(fsm_t *f, ai_ctx_t *ctx);

/**
 * @brief Look at the world once and fire the matching events
 *
 * @param f machine built by enemy_build
 * @param ctx enemy context
 * @return none
 */
void enemy_sense(fsm_t *f, const ai_ctx_t *ctx);

/**
 * @brief Do what the current state says
 *
 * @param f machine
 * @param ctx enemy context
 * @param dt seconds since the last frame
 * @return none
 */
void enemy_act(const fsm_t *f, ai_ctx_t *ctx, float dt);

#endif // ENEMY_H
