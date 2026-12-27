/**
 * @file enemy.h
 * @brief Header for the enemy state machine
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

#ifndef ENEMY_H
#define ENEMY_H

#include "raylib.h"
#include <stdbool.h>

// States of an enemy.
#define ENEMY_STATES 4

/**
 * @brief Enemy states
 */
typedef enum {
  ES_IDLE,   // Standing still.
  ES_CHASE,  // Moving toward the player.
  ES_ATTACK, // Close enough to hit.
  ES_DEAD,   // Gone.
} enemy_state_t;

/**
 * @brief An enemy
 */
typedef struct {
  Vector2 pos;         // Position.
  Vector2 vel;         // Velocity.
  float hp;            // Health.
  float sight;         // Sight radius.
  float range;         // Attack range.
  enemy_state_t state; // Current state.
  float timer;         // State timer.
} enemy_t;

/**
 * @brief Start an enemy at idle
 *
 * @param e enemy
 * @param pos position
 * @param hp health
 * @param sight sight radius
 * @param range attack range
 * @return none
 */
void enemy_init(enemy_t *e, Vector2 pos, float hp, float sight, float range);

/**
 * @brief Distance between two points
 *
 * @param a first
 * @param b second
 * @return distance
 */
float enemy_dist(Vector2 a, Vector2 b);

/**
 * @brief Update the enemy against a player position
 *
 * @param e enemy
 * @param player player position
 * @param dt seconds since the last update
 * @return true when a swing landed in this update
 */
bool enemy_update(enemy_t *e, Vector2 player, float dt);

/**
 * @brief Update the enemy, walking toward a waypoint instead of the player
 *
 * @param e enemy
 * @param player player position, decides sight and attacks
 * @param goal point to walk toward while chasing
 * @param dt seconds since the last update
 * @return true when a swing landed in this update
 */
bool enemy_update_to(enemy_t *e, Vector2 player, Vector2 goal, float dt);

/**
 * @brief Whether the enemy is in attack range
 *
 * @param e enemy
 * @param player player position
 * @return true when in range
 */
bool enemy_in_range(const enemy_t *e, Vector2 player);

/**
 * @brief Whether the enemy is dead
 *
 * @param e enemy
 * @return true at zero health
 */
bool enemy_dead(const enemy_t *e);

#endif // ENEMY_H
