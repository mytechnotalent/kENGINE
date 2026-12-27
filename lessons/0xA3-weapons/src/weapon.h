/**
 * @file weapon.h
 * @brief Header for the weapon animation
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
 * @brief Weapon state: the frame follows from the cooldown
 */
typedef struct {
  int frame_count; // Frames in the sheet, frame 0 at rest.
  float fire_rate; // Shots per second.
  float cooldown;  // Seconds until ready.
  bool firing;     // True from a shot until the next update.
} weapon_t;

/**
 * @brief Set up a weapon, ready to fire
 *
 * @param w weapon
 * @param frames frames in the sheet, at least 1
 * @param rate shots per second, above 0
 * @return none
 */
void weapon_init(weapon_t *w, int frames, float rate);

/**
 * @brief Fire when ready
 *
 * @param w weapon
 * @return true when a shot was fired
 */
bool weapon_fire(weapon_t *w);

/**
 * @brief Let time pass and end the firing signal
 *
 * @param w weapon
 * @param dt seconds
 * @return none
 */
void weapon_update(weapon_t *w, float dt);

/**
 * @brief Frame to draw
 *
 * @param w weapon
 * @return 0 at rest, then 1 to the last frame during the cooldown
 */
int weapon_frame(const weapon_t *w);

/**
 * @brief Whether the weapon can fire
 *
 * @param w weapon
 * @return true when the cooldown is over
 */
bool weapon_ready(const weapon_t *w);

#endif // WEAPON_H
