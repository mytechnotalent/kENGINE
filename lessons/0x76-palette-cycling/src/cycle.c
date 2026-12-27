/**
 * @file cycle.c
 * @brief Palette cycling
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

#include "cycle.h"
#include <math.h>
#include <string.h>

// Scratch for one rotated range, RGBA per entry.
static unsigned char tmp[CYCLE_LONG * 4];

void cycles_init(cycles_t *c) { c->count = 0; }

bool cycles_add(cycles_t *c, int start, int len, float speed) {
  if (c->count >= CYCLE_MAX || start < 0 || len < 2 || len > CYCLE_LONG)
    return false;
  c->ranges[c->count++] = (cycle_t){start, len, speed};
  return true;
}

/**
 * @brief Rotate one range left by a shift
 *
 * @param pal palette
 * @param cy range
 * @param shift entries, any sign
 * @return none
 */
static void rotate_range(unsigned char *pal, const cycle_t *cy, int shift) {
  int s = ((shift % cy->len) + cy->len) % cy->len;
  for (int i = 0; i < cy->len; ++i)
    memcpy(tmp + i * 4, pal + (cy->start + (i + s) % cy->len) * 4, 4);
  memcpy(pal + cy->start * 4, tmp, (size_t)cy->len * 4);
}

/**
 * @brief Rotate one range by the time elapsed
 *
 * @param pal palette
 * @param n entries
 * @param cy range
 * @param time seconds
 * @return none
 */
static void rotate_at(unsigned char *pal, int n, const cycle_t *cy,
                      float time) {
  if (cy->len > n - cy->start)
    return;
  rotate_range(pal, cy, (int)floorf(time * cy->speed));
}

void cycles_apply(unsigned char *pal, int n, const cycles_t *c, float time) {
  for (int i = 0; i < c->count; ++i)
    rotate_at(pal, n, &c->ranges[i], time);
}
