/**
 * @file arsenal.c
 * @brief The weapon arsenal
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

#include "arsenal.h"
#include <stddef.h>

void arsenal_init(arsenal_t *a) {
  for (int i = 0; i < ARSENAL_MAX; ++i)
    a->owned[i] = false;
  a->active = -1;
}

/**
 * @brief Whether a slot can take a weapon
 *
 * @param a arsenal
 * @param slot slot index
 * @return true when free and in range
 */
static bool free_slot(const arsenal_t *a, int slot) {
  return slot >= 0 && slot < ARSENAL_MAX && !a->owned[slot];
}

/**
 * @brief Make a slot active when nothing is yet
 *
 * @param a arsenal
 * @param slot slot index
 * @return none
 */
static void activate_first(arsenal_t *a, int slot) {
  if (a->active < 0)
    a->active = slot;
}

bool arsenal_add(arsenal_t *a, int slot, const weapon_t *w) {
  if (!free_slot(a, slot))
    return false;
  a->slots[slot] = *w;
  a->owned[slot] = true;
  activate_first(a, slot);
  return true;
}

bool arsenal_select(arsenal_t *a, int slot) {
  if (slot < 0 || slot >= ARSENAL_MAX || !a->owned[slot])
    return false;
  a->active = slot;
  return true;
}

/**
 * @brief Next owned slot after a starting slot, wrapping
 *
 * @param a arsenal
 * @param from slot to start after
 * @return slot, -1 when nothing is owned
 */
static int next_owned(const arsenal_t *a, int from) {
  for (int i = 1; i <= ARSENAL_MAX; ++i) {
    int s = (from + i) % ARSENAL_MAX;
    if (a->owned[s])
      return s;
  }
  return -1;
}

void arsenal_next(arsenal_t *a) {
  int s = next_owned(a, a->active);
  if (s >= 0)
    a->active = s;
}

weapon_t *arsenal_active(arsenal_t *a) {
  if (a->active < 0)
    return NULL;
  return &a->slots[a->active];
}

void arsenal_update(arsenal_t *a, float dt) {
  for (int i = 0; i < ARSENAL_MAX; ++i)
    if (a->owned[i])
      weapon_update(&a->slots[i], dt);
}

int arsenal_owned(const arsenal_t *a) {
  int n = 0;
  for (int i = 0; i < ARSENAL_MAX; ++i)
    n += a->owned[i];
  return n;
}
