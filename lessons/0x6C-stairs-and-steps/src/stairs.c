/**
 * @file stairs.c
 * @brief Stair sequences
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

#include "stairs.h"
#include <math.h>

// Slack for heights that are not exact in binary.
#define EPS 0.001f

bool stairs_build(stairs_t *s, int steps, float first, float rise) {
  if (steps <= 0)
    return false;
  s->count = steps < STAIR_MAX ? steps : STAIR_MAX;
  for (int i = 0; i < s->count; ++i)
    s->heights[i] = first + rise * (float)i;
  return true;
}

int stairs_index(const stairs_t *s, float height) {
  for (int i = s->count - 1; i >= 0; --i)
    if (height >= s->heights[i])
      return i;
  return s->count > 0 ? 0 : -1;
}

bool stairs_can_step(float from, float to, float max_rise) {
  return to - from <= max_rise + EPS;
}

bool stairs_climbable(const stairs_t *s, float max_rise) {
  for (int i = 1; i < s->count; ++i)
    if (!stairs_can_step(0.0f, fabsf(s->heights[i] - s->heights[i - 1]),
                         max_rise))
      return false;
  return true;
}

float stairs_total(const stairs_t *s) {
  return s->count > 0 ? s->heights[s->count - 1] - s->heights[0] : 0.0f;
}
