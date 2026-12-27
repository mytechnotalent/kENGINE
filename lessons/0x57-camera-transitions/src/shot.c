/**
 * @file shot.c
 * @brief Camera shots and transitions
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

#include "shot.h"
#include "raymath.h"

void cut_init(cut_t *c) {
  c->count = 0;
  c->from = 0;
  c->to = 0;
  c->time = 0.0f;
  c->active = false;
}

bool cut_add(cut_t *c, shot_t s) {
  if (c->count >= SHOT_MAX)
    return false;
  c->shots[c->count++] = s;
  return true;
}

bool cut_play(cut_t *c, int from, int to) {
  if (from < 0 || to < 0 || from >= c->count || to >= c->count || from == to)
    return false;
  c->from = from, c->to = to, c->time = 0.0f, c->active = true;
  c->start = c->shots[from];
  return true;
}

bool cut_to(cut_t *c, int to) {
  if (to < 0 || to >= c->count || (!c->active && to == c->from))
    return false;
  c->start = cut_sample(c);
  c->to = to, c->time = 0.0f, c->active = true;
  return true;
}

void cut_update(cut_t *c, float dt) {
  if (!c->active)
    return;
  c->time += dt;
  if (c->time < c->shots[c->to].duration)
    return;
  c->time = 0.0f, c->from = c->to, c->active = false;
}

/**
 * @brief Eased progress of the transition
 *
 * @param c shots
 * @return 0..1
 */
static float progress(const cut_t *c) {
  if (!c->active || c->shots[c->to].duration <= 0.0f)
    return 1.0f;
  return ease_in_out(Clamp(c->time / c->shots[c->to].duration, 0.0f, 1.0f));
}

shot_t cut_sample(const cut_t *c) {
  float t = progress(c);
  const shot_t *a = &c->start, *b = &c->shots[c->to];
  return (shot_t){Vector3Lerp(a->pos, b->pos, t),
                  Vector3Lerp(a->target, b->target, t),
                  a->fov + (b->fov - a->fov) * t, 0.0f};
}

float ease_in_out(float t) {
  t = Clamp(t, 0.0f, 1.0f);
  return t * t * (3.0f - 2.0f * t);
}
