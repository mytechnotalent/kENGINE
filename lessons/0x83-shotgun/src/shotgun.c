/**
 * @file shotgun.c
 * @brief The shotgun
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

#include "shotgun.h"
#include "raymath.h"

void shotgun_init(shotgun_t *s, unsigned seed) {
  weapon_init(&s->gun, SHOTGUN_MAG, SHOTGUN_FIRE, SHOTGUN_RELOAD);
  rng_seed(&s->rng, seed);
  s->held = false;
  for (int i = 0; i < SHOTGUN_PELLETS; ++i)
    s->deviations[i] = 0.0f;
}

/**
 * @brief Sample one deviation for every pellet
 *
 * @param s shotgun
 * @return none
 */
static void scatter(shotgun_t *s) {
  for (int i = 0; i < SHOTGUN_PELLETS; ++i)
    s->deviations[i] = (rng_float(&s->rng) * 2.0f - 1.0f) * SHOTGUN_SPREAD;
}

bool shotgun_pull(shotgun_t *s, bool trigger) {
  bool pressed = trigger && !s->held;
  s->held = trigger;
  if (!pressed || !weapon_fire(&s->gun))
    return false;
  scatter(s);
  return true;
}

void shotgun_update(shotgun_t *s, float dt) { weapon_update(&s->gun, dt); }

int shotgun_pellet_dirs(const shotgun_t *s, Vector2 aim, Vector2 *out,
                        int max) {
  int n = SHOTGUN_PELLETS < max ? SHOTGUN_PELLETS : max;
  for (int i = 0; i < n; ++i)
    out[i] = Vector2Rotate(aim, s->deviations[i]);
  return n;
}
