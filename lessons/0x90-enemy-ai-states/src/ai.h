/**
 * @file ai.h
 * @brief Header for the enemy AI states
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

#ifndef AI_H
#define AI_H

#include "raylib.h"
#include <stdbool.h>

// States of the AI.
#define AI_STATES 5
// Sight radius in pixels.
#define AI_SIGHT 150.0f
// Hearing radius in pixels, larger than sight.
#define AI_HEAR 220.0f

/**
 * @brief AI states
 */
typedef enum {
  AI_PATROL, // Walking a route.
  AI_ALERT,  // Heard something.
  AI_CHASE,  // Pursuing the player.
  AI_SEARCH, // Lost the player, looking around.
  AI_ATTACK, // Close enough to hit.
} ai_state_t;

/**
 * @brief An AI enemy
 */
typedef struct {
  Vector2 pos;      // Position.
  Vector2 vel;      // Velocity.
  ai_state_t state; // Current state.
  float timer;      // State timer.
  Vector2 last;     // Last known player position.
  int patrol;       // Index of the next waypoint.
  Vector2 pts[4];   // Patrol waypoints.
  int npts;         // Number of waypoints.
} ai_t;

/**
 * @brief Start patrolling a route
 *
 * @param a ai
 * @param pos start
 * @param pts waypoints
 * @param npts number of waypoints
 * @return none
 */
void ai_init(ai_t *a, Vector2 pos, const Vector2 *pts, int npts);

/**
 * @brief Distance between two points
 *
 * @param a first
 * @param b second
 * @return distance
 */
float ai_dist(Vector2 a, Vector2 b);

/**
 * @brief Update the AI against a player position and sight test
 *
 * @param a ai
 * @param player player position
 * @param seen whether the player is visible this frame
 * @param dt seconds since the last frame
 * @return none
 */
void ai_update(ai_t *a, Vector2 player, bool seen, float dt);

/**
 * @brief Whether the AI is chasing or attacking
 *
 * @param a ai
 * @return true when in pursuit
 */
bool ai_pursuing(const ai_t *a);

#endif // AI_H
