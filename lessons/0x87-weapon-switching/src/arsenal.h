/**
 * @file arsenal.h
 * @brief Header for the weapon arsenal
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

#ifndef ARSENAL_H
#define ARSENAL_H

#include "weapon.h"
#include <stdbool.h>

// Slots in the arsenal.
#define ARSENAL_MAX 4

/**
 * @brief Owned weapons and the active one
 */
typedef struct {
  weapon_t slots[ARSENAL_MAX]; // Weapons.
  bool owned[ARSENAL_MAX];     // Slots in the inventory.
  int active;                  // Selected slot, -1 when empty.
} arsenal_t;

/**
 * @brief Empty the arsenal
 *
 * @param a arsenal
 * @return none
 */
void arsenal_init(arsenal_t *a);

/**
 * @brief Put a weapon in a free slot, activating it if it is the first
 *
 * @param a arsenal
 * @param slot 0..ARSENAL_MAX-1
 * @param w weapon to copy in
 * @return true when added
 */
bool arsenal_add(arsenal_t *a, int slot, const weapon_t *w);

/**
 * @brief Select an owned slot
 *
 * @param a arsenal
 * @param slot 0..ARSENAL_MAX-1
 * @return true when selected
 */
bool arsenal_select(arsenal_t *a, int slot);

/**
 * @brief Select the next owned slot, wrapping around
 *
 * @param a arsenal
 * @return none
 */
void arsenal_next(arsenal_t *a);

/**
 * @brief The selected weapon
 *
 * @param a arsenal
 * @return weapon, NULL when nothing is owned
 */
weapon_t *arsenal_active(arsenal_t *a);

/**
 * @brief Advance every owned weapon's timers
 *
 * Holstered weapons keep ticking, so a reload finishes while you
 * switch away.
 *
 * @param a arsenal
 * @param dt seconds since the last frame
 * @return none
 */
void arsenal_update(arsenal_t *a, float dt);

/**
 * @brief Number of owned weapons
 *
 * @param a arsenal
 * @return count
 */
int arsenal_owned(const arsenal_t *a);

#endif // ARSENAL_H
