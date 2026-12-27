/**
 * @file weapon.h
 * @brief Header for the weapon state machine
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

#ifndef WEAPON_H
#define WEAPON_H

#include <stdbool.h>

/**
 * @brief States of a weapon
 */
typedef enum {
  WEAPON_READY,     // Can fire.
  WEAPON_FIRING,    // Between shots.
  WEAPON_RELOADING, // Refilling.
  WEAPON_STATES,    // Number of states
} weapon_state_t;

/**
 * @brief Weapon state
 */
typedef struct {
  int ammo;             // Rounds loaded.
  int mag;              // Magazine size.
  float fire_time;      // Seconds between shots.
  float reload_time;    // Seconds to reload.
  float timer;          // Seconds left in the current state.
  weapon_state_t state; // Current state.
} weapon_t;

/**
 * @brief Fill the magazine and get ready
 *
 * @param w weapon
 * @param mag magazine size
 * @param fire_time seconds between shots
 * @param reload_time seconds to reload
 * @return none
 */
void weapon_init(weapon_t *w, int mag, float fire_time, float reload_time);

/**
 * @brief Try to fire one round
 *
 * @param w weapon
 * @return true when a shot happened
 */
bool weapon_fire(weapon_t *w);

/**
 * @brief Start a reload when there is room and it is not running
 *
 * @param w weapon
 * @return none
 */
void weapon_reload(weapon_t *w);

/**
 * @brief Advance the cooldown or reload
 *
 * @param w weapon
 * @param dt seconds since the last frame
 * @return none
 */
void weapon_update(weapon_t *w, float dt);

/**
 * @brief Rounds loaded
 *
 * @param w weapon
 * @return ammo
 */
int weapon_ammo(const weapon_t *w);

#endif // WEAPON_H
