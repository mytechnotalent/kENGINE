/**
 * @file weapon_def.h
 * @brief Turn content rows into weapon definitions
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

#ifndef WEAPON_DEF_H
#define WEAPON_DEF_H

#include "content.h"
#include <stdbool.h>

/**
 * @brief A weapon definition
 */
typedef struct {
  char name[CONTENT_TEXT]; // Weapon name.
  int damage;              // Damage per shot.
} weapon_def_t;

/**
 * @brief Build one weapon from a content row
 *
 * @param e row, may be NULL
 * @param out receives the weapon
 * @return true for a weapon row with a value above zero
 */
bool weapon_from_entry(const content_entry_t *e, weapon_def_t *out);

/**
 * @brief Build every weapon of a table, only when the whole table is valid
 *
 * @param t table
 * @param out receives the weapons
 * @param max capacity of out
 * @return number built, 0 when validation fails
 */
int weapon_defs_from(const content_table_t *t, weapon_def_t *out, int max);

#endif // WEAPON_DEF_H
