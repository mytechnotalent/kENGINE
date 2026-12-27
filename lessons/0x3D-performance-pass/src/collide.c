/**
 * @file collide.c
 * @brief The two neighbour counters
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

#include "collide.h"
#include "spatial.h"

// Scratch ids for one query.
static int ids[SPATIAL_MAX];
// The hash, rebuilt by every count.
static spatial_t grid;

// The hash must have room for every point the demo can show.
_Static_assert(SPATIAL_MAX >= COLLIDE_MAX, "raise SPATIAL_MAX");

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

/**
 * @brief Neighbours of one point, all pairs
 *
 * @param pts points
 * @param n count
 * @param i point index
 * @param r2 squared radius
 * @return neighbours, not counting itself
 */
static int count_from(const Vector2 *pts, int n, int i, float r2) {
  int c = 0;
  for (int j = 0; j < n; ++j)
    if (j != i && dist2(pts[i], pts[j]) <= r2)
      ++c;
  return c;
}

int count_brute(const Vector2 *pts, int n, float radius) {
  float r2 = radius * radius;
  int total = 0;
  for (int i = 0; i < n; ++i)
    total += count_from(pts, n, i, r2);
  return total;
}

/**
 * @brief Insert every point into the hash
 *
 * @param g hash
 * @param pts points
 * @param n count
 * @return false when a point did not fit
 */
static bool fill(spatial_t *g, const Vector2 *pts, int n) {
  spatial_init(g);
  for (int i = 0; i < n; ++i)
    if (!spatial_insert(g, i, pts[i]))
      return false;
  return true;
}

int count_hash(const Vector2 *pts, int n, float radius) {
  if (!fill(&grid, pts, n))
    return -1;
  int total = 0;
  for (int i = 0; i < n; ++i)
    total += spatial_query(&grid, pts[i], radius, ids, SPATIAL_MAX) - 1;
  return total;
}
