/**
 * @file sane.c
 * @brief Doubts about numbers from a file
 * @author Kevin Thomas
 * @date December 26, 2026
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

#include "sane.h"
#include <math.h>

// Fastest walk. A direction of length 1 can be a little longer by rounding.
#define WALK_LIMIT 1.001f
// Farthest turn in one step in radians, more than ten times around.
#define TURN_LIMIT 100.0f

bool sane_player(const player_t *p) {
  bool ok = p->weapon >= 0 && p->weapon < WEAPON_COUNT;
  for (int i = 0; i < AMMO_COUNT; ++i)
    ok = ok && p->ammo[i] >= 0 && p->ammo[i] <= AMMO_MAX[i];
  return ok && p->health.hp >= 0.0f && p->health.hp <= HEALTH_MAX &&
         p->health.armor >= 0.0f && p->health.armor <= ARMOR_MAX;
}

bool sane_command(const cmd_t *c) {
  return fabsf(c->forward) <= WALK_LIMIT && fabsf(c->strafe) <= WALK_LIMIT &&
         fabsf(c->turn) <= TURN_LIMIT && fabsf(c->tilt) <= TURN_LIMIT &&
         c->weapon >= 0 && c->weapon <= WEAPON_COUNT;
}
