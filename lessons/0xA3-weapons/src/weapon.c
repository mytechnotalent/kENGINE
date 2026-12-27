/**
 * @file weapon.c
 * @brief A weapon whose animation follows its cooldown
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

void weapon_init(weapon_t *w, int frames, float rate) {
  w->frame_count = frames > 0 ? frames : 1;
  w->fire_rate = rate > 0.0f ? rate : 1.0f;
  w->cooldown = 0.0f;
  w->firing = false;
}

bool weapon_fire(weapon_t *w) {
  if (!weapon_ready(w))
    return false;
  w->cooldown = 1.0f / w->fire_rate;
  w->firing = true;
  return true;
}

void weapon_update(weapon_t *w, float dt) {
  w->firing = false;
  w->cooldown -= dt;
  if (w->cooldown < 0.0f)
    w->cooldown = 0.0f;
}

int weapon_frame(const weapon_t *w) {
  int last = w->frame_count - 1;
  if (weapon_ready(w) || last == 0)
    return 0;
  float done = 1.0f - w->cooldown * w->fire_rate;
  int frame = 1 + (int)(done * (float)last);
  return frame > last ? last : frame;
}

bool weapon_ready(const weapon_t *w) { return w->cooldown <= 0.0f; }
