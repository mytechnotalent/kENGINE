/**
 * @file shotgun.h
 * @brief Header for the shotgun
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

#ifndef SHOTGUN_H
#define SHOTGUN_H

#include "raylib.h"
#include "rng.h"
#include "weapon.h"
#include <stdbool.h>

// Pellets per shot.
#define SHOTGUN_PELLETS 8
// Maximum spread in radians, each way.
#define SHOTGUN_SPREAD 0.18f
// Magazine and timings.
#define SHOTGUN_MAG 6
#define SHOTGUN_FIRE 0.7f
#define SHOTGUN_RELOAD 1.6f

/**
 * @brief A shotgun: a weapon plus a cone of pellet deviations
 */
typedef struct {
  weapon_t gun;                      // Ammo and timers.
  rng_t rng;                         // Spread source.
  bool held;                         // Trigger state at the last call.
  float deviations[SHOTGUN_PELLETS]; // Last shot's angles in radians.
} shotgun_t;

/**
 * @brief Load a fresh shotgun
 *
 * @param s shotgun
 * @param seed spread seed
 * @return none
 */
void shotgun_init(shotgun_t *s, unsigned seed);

/**
 * @brief Pull the trigger, firing only on the press edge
 *
 * A shot scatters every pellet's deviation.
 *
 * @param s shotgun
 * @param trigger true while the button is held
 * @return true when a shot happened
 */
bool shotgun_pull(shotgun_t *s, bool trigger);

/**
 * @brief Advance the weapon timers
 *
 * @param s shotgun
 * @param dt seconds since the last frame
 * @return none
 */
void shotgun_update(shotgun_t *s, float dt);

/**
 * @brief Rotate an aim direction once per pellet
 *
 * @param s shotgun
 * @param aim aim direction
 * @param out receives the pellet directions
 * @param max capacity of out
 * @return number of directions written
 */
int shotgun_pellet_dirs(const shotgun_t *s, Vector2 aim, Vector2 *out, int max);

#endif // SHOTGUN_H
