/**
 * @file raycaster.c
 * @brief The grid raycast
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

#include "raycaster.h"
#include <math.h>

/**
 * @brief DDA traversal state
 */
typedef struct {
  int x, y;           // Cell.
  int step_x, step_y; // Steps per axis.
  int side;           // Side of the last step.
  float dx, dy;       // Distance per cell.
  float sx, sy;       // Distance to the next boundary.
} dda_t;

/**
 * @brief Whether a cell is solid, outside counts
 *
 * @param g map
 * @param x column
 * @param y row
 * @return true when solid
 */
static bool solid(const mapgrid_t *g, int x, int y) {
  if (x < 0 || y < 0 || x >= g->width || y >= g->height)
    return true;
  return g->rows[y][x] == '#';
}

/**
 * @brief Set up a traversal
 *
 * @param d state
 * @param o origin
 * @param dir unit direction
 * @return none
 */
static void dda_init(dda_t *d, Vector2 o, Vector2 dir) {
  d->x = (int)floorf(o.x), d->y = (int)floorf(o.y);
  d->dx = fabsf(1.0f / dir.x), d->dy = fabsf(1.0f / dir.y);
  d->step_x = dir.x < 0 ? -1 : 1, d->step_y = dir.y < 0 ? -1 : 1;
  d->sx = (dir.x < 0 ? o.x - (float)d->x : (float)(d->x + 1) - o.x) * d->dx;
  d->sy = (dir.y < 0 ? o.y - (float)d->y : (float)(d->y + 1) - o.y) * d->dy;
  d->side = 0;
}

/**
 * @brief Step to the next cell boundary
 *
 * @param d state
 * @return none
 */
static void dda_step(dda_t *d) {
  if (d->sy < d->sx)
    d->y += d->step_y, d->sy += d->dy, d->side = 1;
  else
    d->x += d->step_x, d->sx += d->dx, d->side = 0;
}

/**
 * @brief Fractional position along the hit wall
 *
 * @param o origin
 * @param dir direction
 * @param h hit with distance and side set
 * @return 0..1 texture coordinate
 */
static float wall_texture(Vector2 o, Vector2 dir, const hit_t *h) {
  float wall = h->side ? o.x + h->dist * dir.x : o.y + h->dist * dir.y;
  return wall - floorf(wall);
}

/**
 * @brief Build the hit from the final state
 *
 * @param d state
 * @param o origin
 * @param dir direction
 * @param g map
 * @return hit
 */
static hit_t finish(const dda_t *d, Vector2 o, Vector2 dir,
                    const mapgrid_t *g) {
  hit_t h = {0};
  h.x = d->x, h.y = d->y, h.side = d->side, h.hit = solid(g, d->x, d->y);
  h.dist = d->side ? d->sy - d->dy : d->sx - d->dx;
  h.tex = wall_texture(o, dir, &h);
  return h;
}

hit_t cast_ray(const mapgrid_t *g, Vector2 origin, Vector2 dir, float max) {
  dda_t d;
  dda_init(&d, origin, dir);
  while (!solid(g, d.x, d.y) && fminf(d.sx, d.sy) < max)
    dda_step(&d);
  return finish(&d, origin, dir, g);
}

Vector2 column_ray(Vector2 forward, float x, float width, float tan_half) {
  float cam = (2.0f * x / width - 1.0f) * tan_half;
  return (Vector2){forward.x - forward.y * cam, forward.y + forward.x * cam};
}

float project_size(float size, float dist, float width, float tan_half) {
  return size / fmaxf(dist, 0.01f) * width / (2.0f * tan_half);
}

bool map_blocked(const mapgrid_t *g, Vector2 p) {
  return solid(g, (int)floorf(p.x), (int)floorf(p.y));
}

Vector2 map_slide(const mapgrid_t *g, Vector2 p, Vector2 step) {
  Vector2 x = {p.x + step.x, p.y};
  p = map_blocked(g, x) ? p : x;
  Vector2 y = {p.x, p.y + step.y};
  return map_blocked(g, y) ? p : y;
}
