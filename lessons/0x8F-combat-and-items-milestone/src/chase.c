/**
 * @file chase.c
 * @brief Following a distance field one cell at a time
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

#include "chase.h"
#include <math.h>

// The four neighbors in the order they are tried.
static const cell_t DIRS[4] = {{-1, 0}, {1, 0}, {0, -1}, {0, 1}};

int chase_dist(const field_t *f, cell_t c) {
  if (c.x < 0 || c.y < 0 || c.x >= f->width || c.y >= f->height)
    return -1;
  return f->dist[c.y * f->width + c.x];
}

/**
 * @brief One of the four neighbors of a cell
 *
 * @param c cell
 * @param i direction, 0 to 3
 * @return neighbor cell, possibly outside the grid
 */
static cell_t neighbor(cell_t c, int i) {
  return (cell_t){c.x + DIRS[i].x, c.y + DIRS[i].y};
}

cell_t chase_next(const field_t *f, cell_t from) {
  int d = chase_dist(f, from);
  for (int i = 0; d > 0 && i < 4; ++i)
    if (chase_dist(f, neighbor(from, i)) == d - 1)
      return neighbor(from, i);
  return from;
}

void walker_tick(walker_t *w, float dt) { w->wait = fmaxf(0.0f, w->wait - dt); }

bool walker_step(walker_t *w, cell_t to, float period) {
  if (w->wait > 0.0f || (to.x == w->at.x && to.y == w->at.y))
    return false;
  w->at = to;
  w->wait = period;
  return true;
}
