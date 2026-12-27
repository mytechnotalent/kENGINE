/**
 * @file types.h
 * @brief Header for three enemy types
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

#ifndef TYPES_H
#define TYPES_H

#include "raylib.h"
#include <stdbool.h>

/**
 * @brief Kinds of enemy
 */
typedef enum {
  TYPE_GRUNT, // Slow, steady melee.
  TYPE_IMP,   // Fast, ranged.
  TYPE_DEMON, // Tough, hits hard.
  TYPE_COUNT, // Number of kinds.
} type_kind_t;

/**
 * @brief Stats for one kind
 */
typedef struct {
  float hp;       // Health.
  float speed;    // Chase speed.
  float sight;    // Sight radius.
  float range;    // Attack range.
  float damage;   // Damage per hit.
  float cooldown; // Seconds between attacks.
  Color color;    // Tint.
} type_stats_t;

/**
 * @brief An enemy with a kind
 */
typedef struct {
  Vector2 pos;        // Position.
  Vector2 vel;        // Velocity.
  type_kind_t kind;   // Which kind.
  type_stats_t stats; // Copied stats.
  float hp;           // Health left.
  float timer;        // Seconds until ready.
  bool alive;         // Still alive.
} typed_t;

/**
 * @brief Stats table for all kinds
 */
extern const type_stats_t TYPE_STATS[TYPE_COUNT];

/**
 * @brief Start an enemy of a kind
 *
 * @param t enemy
 * @param kind kind
 * @param pos position
 * @return none
 */
void typed_init(typed_t *t, type_kind_t kind, Vector2 pos);

/**
 * @brief Distance between two points
 *
 * @param a first
 * @param b second
 * @return distance
 */
float typed_dist(Vector2 a, Vector2 b);

/**
 * @brief Update the enemy against a player
 *
 * @param t enemy
 * @param player player position
 * @param dt seconds since the last update
 * @return damage dealt to the player in this update, 0 when none
 */
float typed_update(typed_t *t, Vector2 player, float dt);

/**
 * @brief Whether the enemy is dead
 *
 * @param t enemy
 * @return true at zero health
 */
bool typed_dead(const typed_t *t);

/**
 * @brief Damage the enemy
 *
 * @param t enemy
 * @param amount damage
 * @return none
 */
void typed_hurt(typed_t *t, float amount);

#endif // TYPES_H
