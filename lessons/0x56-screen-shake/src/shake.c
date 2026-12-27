/**
 * @file shake.c
 * @brief The screen shake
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

#include "shake.h"
#include "raymath.h"
#include <math.h>

/**
 * @brief Hash a lattice point to 0..1
 *
 * @param i lattice index
 * @param seed unused constant
 * @return value in 0..1
 */
static float hash01(int i, int seed) {
  unsigned h = (unsigned)i * 374761393u + (unsigned)seed * 668265263u;
  h = (h ^ (h >> 13)) * 1274126177u;
  return (float)((h ^ (h >> 16)) & 0xFFFFFFu) / 16777215.0f;
}

void shake_init(shake_t *s, float decay, float offset, float angle) {
  s->trauma = 0.0f;
  s->decay = decay;
  s->offset = offset;
  s->angle = angle;
  s->frequency = 25.0f;
  s->time = 0.0f;
}

void shake_add(shake_t *s, float amount) {
  s->trauma = Clamp(s->trauma + amount, 0.0f, 1.0f);
}

void shake_update(shake_t *s, float dt) {
  s->time += dt;
  s->trauma = fmaxf(s->trauma - s->decay * dt, 0.0f);
}

float shake_amount(const shake_t *s) { return s->trauma * s->trauma; }

/**
 * @brief Interpolate two values
 *
 * @param a start
 * @param b end
 * @param t amount
 * @return interpolated value
 */
static float lerp01(float a, float b, float t) { return a + (b - a) * t; }

float shake_noise(float seed, float t) {
  int i = (int)floorf(t), k = (int)seed;
  float f = t - (float)i;
  f = f * f * (3.0f - 2.0f * f);
  return lerp01(hash01(i, k), hash01(i + 1, k), f) * 2.0f - 1.0f;
}

Vector2 shake_offset(const shake_t *s) {
  float a = shake_amount(s) * s->offset;
  float t = s->time * s->frequency;
  return (Vector2){a * shake_noise(1.0f, t), a * shake_noise(2.0f, t)};
}

float shake_angle(const shake_t *s) {
  return shake_amount(s) * s->angle * shake_noise(3.0f, s->time * s->frequency);
}
