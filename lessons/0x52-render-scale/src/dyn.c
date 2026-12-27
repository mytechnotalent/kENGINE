/**
 * @file dyn.c
 * @brief The dynamic resolution controller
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

#include "dyn.h"
#include "raymath.h"

// Scale lost per over-budget frame.
#define DOWN 0.04f
// Scale gained per under-budget frame.
#define UP 0.02f
// Fraction of the budget below which we speed up.
#define SLACK 0.8f

void dyn_init(dyn_t *d, float target_ms, float min, float max) {
  d->target_ms = target_ms;
  d->min = min;
  d->max = max;
  d->scale = max;
}

float dyn_update(dyn_t *d, float frame_ms) {
  float step = frame_ms > d->target_ms           ? -DOWN
               : frame_ms < d->target_ms * SLACK ? UP
                                                 : 0.0f;
  d->scale = Clamp(d->scale + step, d->min, d->max);
  return d->scale;
}

int dyn_size(int full, float scale) {
  int n = (int)((float)full * scale + 0.5f);
  return n < 16 ? 16 : n;
}
