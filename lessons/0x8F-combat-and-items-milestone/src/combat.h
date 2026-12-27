/**
 * @file combat.h
 * @brief Header for the full combat loop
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

#ifndef COMBAT_H
#define COMBAT_H

#include "enemy.h"
#include "level.h"
#include "pickup.h"
#include "projectile.h"
#include "weapon.h"

// Number of enemies and items in the milestone.
#define ENEMIES 3
#define ITEMS 3
// Shells carried at the start and the most that fit.
#define SHELLS_START 4
#define SHELLS_MAX 12
// Damage of one shot, one rocket and one enemy bite.
#define SHOT_DAMAGE 25.0f
#define ROCKET_DAMAGE 50.0f
#define BITE_DAMAGE 10.0f
// Shells one rocket costs.
#define ROCKET_COST 2

/**
 * @brief What the player wants to do in one step
 */
typedef struct {
  Vector2 move; // Direction, each axis -1..1.
  Vector2 aim;  // Point to shoot at, in pixels.
  bool fire;    // Trigger held.
  bool rocket;  // Rocket key held.
} combat_cmd_t;

/**
 * @brief The whole combat loop in one value
 */
typedef struct {
  level_t level;            // Walls and door, 0x8C and 0x8E.
  field_t field;            // Distances to the player, 0x8E.
  Vector2 at;               // Player position.
  player_t pl;              // Health, armor and shells, 0x8A and 0x8B.
  keys_t keys;              // Carried keys, 0x8C.
  weapon_t gun;             // Fire timing, 0x81.
  proj_t rocket;            // The one rocket in flight, 0x89.
  hs_hit_t shot;            // Where the last shot ended, 0x88.
  enemy_t enemies[ENEMIES]; // State machines, 0x8D.
  bool awake[ENEMIES];      // Enemies that have noticed the player.
  pickup_t items[ITEMS];    // Medkit, shells and armor, 0x8B.
  Vector2 key_at;           // Where the red key lies.
} combat_t;

/**
 * @brief Start the combat loop
 *
 * @param c combat
 * @return none
 */
void combat_init(combat_t *c);

/**
 * @brief Fire one shell at a point
 *
 * @param c combat
 * @param aim point to shoot at
 * @return true when a shell was spent
 */
bool combat_fire(combat_t *c, Vector2 aim);

/**
 * @brief Launch the rocket at a point
 *
 * @param c combat
 * @param aim point to fly toward
 * @return true when it was launched
 */
bool combat_rocket(combat_t *c, Vector2 aim);

/**
 * @brief Advance everything by one fixed step, nothing once won or lost
 *
 * @param c combat
 * @param cmd what the player wants
 * @param dt seconds
 * @return none
 */
void combat_update(combat_t *c, const combat_cmd_t *cmd, float dt);

/**
 * @brief Whether every enemy is dead
 *
 * @param c combat
 * @return true when won
 */
bool combat_won(const combat_t *c);

/**
 * @brief Whether the player is dead
 *
 * @param c combat
 * @return true when lost
 */
bool combat_lost(const combat_t *c);

#endif // COMBAT_H
