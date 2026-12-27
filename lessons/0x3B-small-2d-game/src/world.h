/**
 * @file world.h
 * @brief The survival game: player, coins and enemies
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

#ifndef WORLD_H
#define WORLD_H

#include "eventq.h"
#include "raylib.h"

// Arena size in pixels.
#define ARENA_W 800
#define ARENA_H 450
// Player square side in pixels.
#define PLAYER_SIZE 24.0f
// Coin and enemy radii in pixels.
#define COIN_R 7.0f
#define ENEMY_R 10.0f
// Player speed in pixels per second.
#define PLAYER_SPEED 260.0f
// Enemies never appear closer to the player than this many pixels.
#define SAFE_DISTANCE 150.0f
// Coins kept in the world and enemies allowed.
#define COINS 8
#define ENEMIES 32

/**
 * @brief Everything that exists during one run
 */
typedef struct {
  Vector2 player;           // Player center.
  Vector2 coins[COINS];     // Coin centers.
  Vector2 enemies[ENEMIES]; // Enemy centers.
  int enemy_count;          // Enemies in use.
  int coin_count;           // Coins collected.
  float elapsed;            // Seconds survived.
  float spawn_timer;        // Seconds since the last spawn.
  eventq_t events;          // What happened, for the rest of the game.
} world_t;

/**
 * @brief Start a new run
 *
 * @param w world
 * @return none
 */
void world_reset(world_t *w);

/**
 * @brief Advance the run by one frame
 *
 * Pushes EV_COIN for every coin collected and one EV_HIT when an enemy
 * touches the player.
 *
 * @param w world
 * @param dir direction keys, each axis -1, 0 or 1
 * @param dt seconds since the last frame
 * @return none
 */
void world_step(world_t *w, Vector2 dir, float dt);

/**
 * @brief The player's square, for drawing and for collisions
 *
 * @param w world
 * @return rectangle in pixels
 */
Rectangle world_player_box(const world_t *w);

/**
 * @brief A random spot where an enemy may appear
 *
 * @param w world
 * @return point at least SAFE_DISTANCE from the player
 */
Vector2 world_spawn_spot(const world_t *w);

#endif // WORLD_H
