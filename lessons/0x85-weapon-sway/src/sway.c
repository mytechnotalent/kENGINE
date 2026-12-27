/**
 * @file sway.c
 * @brief The weapon sway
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

#include "sway.h"
#include "raymath.h"

void sway_init(sway_t *s) { s->offset = (Vector2){0}; }

/**
 * @brief Shorten a vector to a maximum length
 *
 * @param v vector
 * @param max maximum length
 * @return shortened vector
 */
static Vector2 clamp_len(Vector2 v, float max) {
  float len = Vector2Length(v);
  if (len <= max)
    return v;
  return Vector2Scale(v, max / len);
}

/**
 * @brief Easing fraction for this frame, capped at one
 *
 * @param dt seconds
 * @return 0..1
 */
static float ease_step(float dt) {
  float step = SWAY_EASE * dt;
  return step > 1.0f ? 1.0f : step;
}

void sway_update(sway_t *s, Vector2 look, float dt) {
  if (dt <= 0.0f)
    return;
  Vector2 target = clamp_len(Vector2Scale(look, -SWAY_GAIN / dt), SWAY_MAX);
  Vector2 delta = Vector2Subtract(target, s->offset);
  s->offset = Vector2Add(s->offset, Vector2Scale(delta, ease_step(dt)));
}

Vector2 sway_offset(const sway_t *s) { return s->offset; }
