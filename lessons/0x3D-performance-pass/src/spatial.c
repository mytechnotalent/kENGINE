/**
 * @file spatial.c
 * @brief The spatial hash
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

#include "spatial.h"
#include <math.h>
#include <string.h>

/**
 * @brief Bucket for a grid cell
 *
 * @param cx cell x
 * @param cy cell y
 * @return bucket index
 */
static int hash_cell(int cx, int cy) {
  unsigned h = (unsigned)cx * 73856093u ^ (unsigned)cy * 19349663u;
  return (int)(h & SPATIAL_MASK);
}

/**
 * @brief Bucket for a world position
 *
 * @param pos position
 * @return bucket index
 */
static int cell_of(Vector2 pos) {
  int cx = (int)floorf(pos.x / SPATIAL_CELL);
  int cy = (int)floorf(pos.y / SPATIAL_CELL);
  return hash_cell(cx, cy);
}

/**
 * @brief Squared distance between two points
 *
 * @param a first point
 * @param b second point
 * @return squared distance
 */
static float dist2(Vector2 a, Vector2 b) {
  float dx = a.x - b.x, dy = a.y - b.y;
  return dx * dx + dy * dy;
}

void spatial_init(spatial_t *s) {
  s->count = 0, s->query = 0;
  memset(s->stamp, 0, sizeof(s->stamp));
  for (int i = 0; i < SPATIAL_CELLS; ++i)
    s->head[i] = -1;
}

void spatial_clear(spatial_t *s) { spatial_init(s); }

bool spatial_insert(spatial_t *s, int id, Vector2 pos) {
  if (s->count >= SPATIAL_MAX)
    return false;
  s->id[s->count] = id, s->pos[s->count] = pos;
  int b = cell_of(pos);
  s->next[s->count] = s->head[b], s->head[b] = s->count++;
  return true;
}

/**
 * @brief Query context shared by the scan helpers
 */
typedef struct {
  spatial_t *s; // Source hash.
  Vector2 pos;  // Query center.
  float r2;     // Squared radius.
  int *out;     // Result ids.
  int max;      // Result capacity.
  int found;    // Results so far.
} query_t;

/**
 * @brief Scan one bucket
 *
 * @param q query context
 * @param b bucket index
 * @return none
 */
static void scan_bucket(query_t *q, int b) {
  for (int i = q->s->head[b]; i >= 0; i = q->s->next[i])
    if (q->s->stamp[i] != q->s->query && q->found < q->max &&
        dist2(q->s->pos[i], q->pos) <= q->r2) {
      q->s->stamp[i] = q->s->query;
      q->out[q->found++] = q->s->id[i];
    }
}

/**
 * @brief Scan every cell in a rectangle
 *
 * @param q query context
 * @param x0 first cell column
 * @param x1 last cell column
 * @param y0 first cell row
 * @param y1 last cell row
 * @return none
 */
static void scan_cells(query_t *q, int x0, int x1, int y0, int y1) {
  for (int y = y0; y <= y1; ++y)
    for (int x = x0; x <= x1; ++x)
      scan_bucket(q, hash_cell(x, y));
}

/**
 * @brief Cell range covered by a query
 *
 * @param pos center
 * @param radius search radius
 * @param x0 first column
 * @param x1 last column
 * @param y0 first row
 * @param y1 last row
 * @return none
 */
static void cell_range(Vector2 pos, float radius, int *x0, int *x1, int *y0,
                       int *y1) {
  *x0 = (int)floorf((pos.x - radius) / SPATIAL_CELL);
  *x1 = (int)floorf((pos.x + radius) / SPATIAL_CELL);
  *y0 = (int)floorf((pos.y - radius) / SPATIAL_CELL);
  *y1 = (int)floorf((pos.y + radius) / SPATIAL_CELL);
}

int spatial_query(spatial_t *s, Vector2 pos, float radius, int *out, int max) {
  query_t q = {s, pos, radius * radius, out, max, 0};
  int x0, x1, y0, y1;
  ++s->query;
  cell_range(pos, radius, &x0, &x1, &y0, &y1);
  scan_cells(&q, x0, x1, y0, y1);
  return q.found;
}
