/**
 * @file grid.c
 * @brief The solid-cell grid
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
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS
 * IN THE SOFTWARE.
 */

#include "grid.h"
#include <math.h>

bool grid_solid(const grid_t *g, int x, int y) {
  if (x < 0 || y < 0 || x >= g->width || y >= g->height)
    return true;
  return g->rows[y][x] == '#';
}

bool grid_blocked(const grid_t *g, float x, float y, float radius) {
  int x1 = (int)floorf(x + radius), y1 = (int)floorf(y + radius);
  for (int cy = (int)floorf(y - radius); cy <= y1; ++cy)
    for (int cx = (int)floorf(x - radius); cx <= x1; ++cx)
      if (grid_solid(g, cx, cy))
        return true;
  return false;
}

Vector2 grid_move(const grid_t *g, Vector2 pos, Vector2 delta, float radius) {
  Vector2 p = pos;
  if (!grid_blocked(g, p.x + delta.x, p.y, radius))
    p.x += delta.x;
  if (!grid_blocked(g, p.x, p.y + delta.y, radius))
    p.y += delta.y;
  return p;
}
