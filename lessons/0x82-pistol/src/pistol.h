/**
 * @file pistol.h
 * @brief Header for the pistol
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

#ifndef PISTOL_H
#define PISTOL_H

#include "raylib.h"
#include "rng.h"
#include "weapon.h"
#include <stdbool.h>

// Maximum spread in radians, each way.
#define PISTOL_SPREAD 0.05f
// Magazine and timings.
#define PISTOL_MAG 12
#define PISTOL_FIRE 0.15f
#define PISTOL_RELOAD 1.0f

/**
 * @brief A pistol: a weapon plus trigger edge and spread
 */
typedef struct {
  weapon_t gun;    // Ammo and timers.
  rng_t rng;       // Spread source.
  bool held;       // Trigger state at the last call.
  float deviation; // Last shot's angle offset in radians.
} pistol_t;

/**
 * @brief Load a fresh pistol
 *
 * @param p pistol
 * @param seed spread seed
 * @return none
 */
void pistol_init(pistol_t *p, unsigned seed);

/**
 * @brief Pull the trigger, firing only on the press edge
 *
 * A held trigger fires once; it must be released and pressed again.
 *
 * @param p pistol
 * @param trigger true while the button is held
 * @return true when a shot happened
 */
bool pistol_pull(pistol_t *p, bool trigger);

/**
 * @brief Advance the weapon timers
 *
 * @param p pistol
 * @param dt seconds since the last frame
 * @return none
 */
void pistol_update(pistol_t *p, float dt);

/**
 * @brief Rotate an aim direction by the last shot's deviation
 *
 * @param p pistol
 * @param aim aim direction
 * @return shot direction
 */
Vector2 pistol_shot_dir(const pistol_t *p, Vector2 aim);

#endif // PISTOL_H
