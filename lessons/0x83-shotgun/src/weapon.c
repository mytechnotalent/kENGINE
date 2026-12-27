/**
 * @file weapon.c
 * @brief The weapon state machine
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

#include "weapon.h"

void weapon_init(weapon_t *w, int mag, float fire_time, float reload_time) {
  w->ammo = mag;
  w->mag = mag;
  w->fire_time = fire_time;
  w->reload_time = reload_time;
  w->timer = 0.0f;
  w->state = WEAPON_READY;
}

bool weapon_fire(weapon_t *w) {
  if (w->state != WEAPON_READY || w->ammo <= 0)
    return false;
  w->ammo--;
  w->timer = w->fire_time;
  w->state = WEAPON_FIRING;
  return true;
}

void weapon_reload(weapon_t *w) {
  if (w->state == WEAPON_RELOADING || w->ammo >= w->mag)
    return;
  w->timer = w->reload_time;
  w->state = WEAPON_RELOADING;
}

/**
 * @brief End the current state when its timer runs out
 *
 * @param w weapon
 * @return none
 */
static void finish(weapon_t *w) {
  if (w->state == WEAPON_RELOADING)
    w->ammo = w->mag;
  w->state = WEAPON_READY;
  w->timer = 0.0f;
}

void weapon_update(weapon_t *w, float dt) {
  if (w->state == WEAPON_READY)
    return;
  w->timer -= dt;
  if (w->timer <= 0.0f)
    finish(w);
}

int weapon_ammo(const weapon_t *w) { return w->ammo; }
