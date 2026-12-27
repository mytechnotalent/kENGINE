/**
 * @file portals.c
 * @brief The portal graph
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

#include "portals.h"
#include "raymath.h"
#include <math.h>
#include <stddef.h>

void portals_init(portal_graph_t *g) { g->count = 0; }

bool portals_add(portal_graph_t *g, int a, int b) {
  if (g->count >= PORTAL_MAX || a < 0 || b < 0 || a >= SECTOR_MAX ||
      b >= SECTOR_MAX || a == b)
    return false;
  g->list[g->count++] = (portal_t){a, b, {0, 0}, {0, 0}};
  return true;
}

/**
 * @brief Spread the mask across one link
 *
 * @param p link
 * @param mask reachable set, updated
 * @return true when a new sector was added
 */
static bool grow(const portal_t *p, unsigned *mask) {
  unsigned a = *mask & (1u << p->a), b = *mask & (1u << p->b);
  if ((a != 0) == (b != 0))
    return false;
  *mask |= a ? 1u << p->b : 1u << p->a;
  return true;
}

/**
 * @brief One pass over every link
 *
 * @param g graph
 * @param mask reachable set, updated
 * @return number of sectors added
 */
static int sweep(const portal_graph_t *g, unsigned *mask) {
  int changes = 0;
  for (int i = 0; i < g->count; ++i)
    changes += grow(&g->list[i], mask);
  return changes;
}

unsigned portals_reach(const portal_graph_t *g, int start) {
  if (start < 0 || start >= SECTOR_MAX)
    return 0;
  unsigned mask = 1u << start;
  for (int changes = 1; changes > 0;)
    changes = sweep(g, &mask);
  return mask;
}

bool portals_door(portal_graph_t *g, portal_t d) {
  if (!portals_add(g, d.a, d.b))
    return false;
  g->list[g->count - 1] = d;
  return true;
}

/**
 * @brief Rewrite a map point as sideways offset and distance ahead
 *
 * @param v viewer
 * @param p map point
 * @return x to the right, y straight ahead
 */
static Vector2 to_view(view_t v, Vector2 p) {
  Vector2 d = Vector2Subtract(p, v.eye), right = {-v.forward.y, v.forward.x};
  return (Vector2){Vector2DotProduct(d, right),
                   Vector2DotProduct(d, v.forward)};
}

/**
 * @brief Sideways offset of one doorway side, cut at the near line when behind
 *
 * @param a the side, in view space
 * @param b the other side, in front when a is behind
 * @return offset at distance 1
 */
static float side_offset(Vector2 a, Vector2 b) {
  if (a.y < PORTAL_NEAR)
    a = Vector2Lerp(a, b, (PORTAL_NEAR - a.y) / (b.y - a.y));
  return a.x / a.y;
}

bool portal_clip(const portal_t *d, view_t v, range_t *r) {
  Vector2 a = to_view(v, d->p), b = to_view(v, d->q);
  if (a.y < PORTAL_NEAR && b.y < PORTAL_NEAR)
    return false;
  float s = side_offset(a, b), t = side_offset(b, a);
  *r = (range_t){fmaxf(r->lo, fminf(s, t)), fminf(r->hi, fmaxf(s, t))};
  return r->lo < r->hi;
}

/**
 * @brief What stays the same during one walk through the graph
 */
typedef struct {
  const portal_graph_t *g; // Graph.
  view_t v;                // Viewer.
  portal_fn fn;            // Callback or NULL.
  void *user;              // Passed to fn.
} walk_t;

/**
 * @brief One step of the walk
 */
typedef struct {
  int sector; // Sector being looked at.
  int door;   // Doorway we came through, -1 at the start.
  int depth;  // Doorways passed so far.
  range_t r;  // Visible part of the picture.
} step_t;

/**
 * @brief Step through one doorway if it is visible
 *
 * @param w walk
 * @param s current step, changed to the next one
 * @param i doorway index
 * @return false when this doorway shows nothing
 */
static bool pass(const walk_t *w, step_t *s, int i) {
  const portal_t *d = &w->g->list[i];
  if (i == s->door || (d->a != s->sector && d->b != s->sector))
    return false;
  s->sector = d->a == s->sector ? d->b : d->a;
  s->door = i, ++s->depth;
  return portal_clip(d, w->v, &s->r);
}

// Defined below; look and visit call each other.
static unsigned visit(const walk_t *w, step_t s);

/**
 * @brief Visit whatever is behind one doorway
 *
 * @param w walk
 * @param s current step
 * @param i doorway index
 * @return bitmask of the visible sectors, 0 when nothing shows
 */
static unsigned look(const walk_t *w, step_t s, int i) {
  return pass(w, &s, i) ? visit(w, s) : 0u;
}

/**
 * @brief Visit a sector and everything behind its doorways
 *
 * @param w walk
 * @param s sector and range
 * @return bitmask of the visible sectors
 */
static unsigned visit(const walk_t *w, step_t s) {
  unsigned mask = 1u << s.sector;
  if (w->fn != NULL)
    w->fn(s.sector, s.r, w->user);
  for (int i = 0; i < w->g->count && s.depth < PORTAL_DEPTH; ++i)
    mask |= look(w, s, i);
  return mask;
}

unsigned portals_see(const portal_graph_t *g, int sector, view_t v, range_t r,
                     portal_fn fn, void *user) {
  if (sector < 0 || sector >= SECTOR_MAX)
    return 0;
  walk_t w = {g, v, fn, user};
  return visit(&w, (step_t){sector, -1, 0, r});
}
