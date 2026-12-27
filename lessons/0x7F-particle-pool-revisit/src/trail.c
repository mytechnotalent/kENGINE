/**
 * @file trail.c
 * @brief Position trails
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
 * FROM, CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS
 * IN THE SOFTWARE.
 */

#include "trail.h"
#include "raymath.h"

void trail_init(trail_t *t) {
  t->head = 0;
  t->count = 0;
}

/**
 * @brief Slot for the next point, dropping the oldest when full
 *
 * @param t trail
 * @return slot index
 */
static int next_slot(trail_t *t) {
  if (t->count < TRAIL_MAX)
    return (t->head + t->count++) % TRAIL_MAX;
  int slot = t->head;
  t->head = (t->head + 1) % TRAIL_MAX;
  return slot;
}

bool trail_push(trail_t *t, Vector2 p) {
  t->points[next_slot(t)] = p;
  return true;
}

Vector2 trail_at(const trail_t *t, int i) {
  if (i < 0 || i >= t->count)
    return (Vector2){0};
  return t->points[(t->head + i) % TRAIL_MAX];
}

int trail_count(const trail_t *t) { return t->count; }

bool trail_push_if(trail_t *t, Vector2 p, float min_dist) {
  if (t->count > 0 && Vector2Distance(trail_at(t, t->count - 1), p) < min_dist)
    return false;
  return trail_push(t, p);
}

int trail_segments(const trail_t *t, seg_t *out, int max) {
  int n = 0;
  for (int i = 1; i < t->count && n < max; ++i)
    out[n++] = (seg_t){trail_at(t, i - 1), trail_at(t, i),
                       (float)i / (float)(t->count - 1)};
  return n;
}
