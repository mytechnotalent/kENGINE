/**
 * @file gamestate.h
 * @brief Header for one run of the game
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

#ifndef GAMESTATE_H
#define GAMESTATE_H

#include "boss.h"
#include "diff.h"
#include "health.h"
#include "life.h"
#include "raylib.h"
#include "types.h"
#include <stdbool.h>

// One enemy of each kind, and one pickup of each kind.
#define ENEMIES 3
#define ITEMS 3
// Size of the arena in pixels.
#define WORLD_W 800.0f
#define WORLD_H 450.0f
// Shells at the start of a run and the most the player can carry.
#define AMMO_START 30
#define AMMO_MAX 60

/**
 * @brief Everything that belongs to one run
 */
typedef struct {
  Vector2 player;           // Player center.
  health_t health;          // Health and armor, from 0x8A.
  life_t life;              // Lives and the game-over flag, from 0x95.
  difficulty_t diff;        // Difficulty of this run, from 0x96.
  int ammo;                 // Shells.
  int score;                // Points.
  typed_t enemies[ENEMIES]; // Grunt, imp and demon, from 0x91.
  boss_t boss;              // The boss, from 0x92.
  bool boss_awake;          // The boss has joined the fight.
  Vector2 items[ITEMS];     // Medkit, armor and crate positions.
  bool item_taken[ITEMS];   // Pickups already used.
  bool won;                 // The boss is dead.
  bool paused;              // Time is stopped.
} gamestate_t;

/**
 * @brief Start a fresh run
 *
 * @param g state
 * @param level difficulty
 * @return none
 */
void gamestate_init(gamestate_t *g, diff_t level);

/**
 * @brief Start again at the same difficulty
 *
 * @param g state
 * @return none
 */
void gamestate_restart(gamestate_t *g);

/**
 * @brief Walk, staying inside the arena
 *
 * @param g state
 * @param dir wanted direction, any length
 * @param dt seconds
 * @return none
 */
void gamestate_move(gamestate_t *g, Vector2 dir, float dt);

/**
 * @brief Fire one shell at the nearest living target in reach
 *
 * @param g state
 * @return true when a shell was spent
 */
bool gamestate_fire(gamestate_t *g);

/**
 * @brief Advance pickups, enemies, the boss and death
 *
 * @param g state
 * @param dt seconds
 * @return none
 */
void gamestate_update(gamestate_t *g, float dt);

/**
 * @brief Whether the run has ended
 *
 * @param g state
 * @return true when won or out of lives
 */
bool gamestate_over(const gamestate_t *g);

/**
 * @brief Stop time
 *
 * @param g state
 * @return none
 */
void gamestate_pause(gamestate_t *g);

/**
 * @brief Let time run again
 *
 * @param g state
 * @return none
 */
void gamestate_resume(gamestate_t *g);

/**
 * @brief Switch between paused and running
 *
 * @param g state
 * @return none
 */
void gamestate_toggle(gamestate_t *g);

/**
 * @brief Whether time is stopped
 *
 * @param g state
 * @return true when paused
 */
bool gamestate_paused(const gamestate_t *g);

#endif // GAMESTATE_H
