/**
 * @file player.h
 * @brief Header for the player controller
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

#ifndef PLAYER_H
#define PLAYER_H

#include "raylib.h"
#include <stdbool.h>

// Player size and speeds in world units.
#define PLAYER_RADIUS 0.3f
#define PLAYER_SPEED 4.0f
#define JUMP_SPEED 6.0f
#define GRAVITY 20.0f
// Maximum step up in world units.
#define STEP_UP 0.6f
// One map digit in world units.
#define UNIT 0.5f

/**
 * @brief A height map: '#' solid, digits are floor heights
 */
typedef struct {
  int width, height;       // Size.
  const char *const *rows; // Row strings.
} heightmap_t;

/**
 * @brief The player's physical state
 */
typedef struct {
  Vector2 pos;   // Feet position on the map plane.
  float z;       // Height above the datum.
  float vz;      // Vertical velocity.
  float yaw;     // Facing in radians.
  bool grounded; // Standing on a floor.
} player_t;

/**
 * @brief One frame of intent
 */
typedef struct {
  Vector2 move; // Desired direction, each -1..1.
  float look;   // Yaw change in radians.
  bool jump;    // Jump pressed.
} cmd_t;

/**
 * @brief Place the player with its feet at height zero
 *
 * @param p player
 * @param pos initial position
 * @return none
 */
void player_init(player_t *p, Vector2 pos);

/**
 * @brief Advance the player one frame
 *
 * @param p player
 * @param c intent
 * @param m map
 * @param dt seconds since the last frame
 * @return none
 */
void player_update(player_t *p, const cmd_t *c, const heightmap_t *m, float dt);

#endif // PLAYER_H
