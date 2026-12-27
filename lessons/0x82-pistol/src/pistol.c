/**
 * @file pistol.c
 * @brief The pistol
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

#include "pistol.h"
#include "raymath.h"

void pistol_init(pistol_t *p, unsigned seed) {
  weapon_init(&p->gun, PISTOL_MAG, PISTOL_FIRE, PISTOL_RELOAD);
  rng_seed(&p->rng, seed);
  p->held = false;
  p->deviation = 0.0f;
}

bool pistol_pull(pistol_t *p, bool trigger) {
  bool pressed = trigger && !p->held;
  p->held = trigger;
  if (!pressed || !weapon_fire(&p->gun))
    return false;
  p->deviation = (rng_float(&p->rng) * 2.0f - 1.0f) * PISTOL_SPREAD;
  return true;
}

void pistol_update(pistol_t *p, float dt) { weapon_update(&p->gun, dt); }

Vector2 pistol_shot_dir(const pistol_t *p, Vector2 aim) {
  return Vector2Rotate(aim, p->deviation);
}
