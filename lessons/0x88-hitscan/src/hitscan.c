/**
 * @file hitscan.c
 * @brief Hitscan rays against boxes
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

#include "hitscan.h"
#include "raymath.h"
#include <math.h>

/**
 * @brief Clamp an interval by one axis slab
 *
 * A ray parallel to the axis keeps the interval only when it lies
 * inside the slab.
 *
 * @param o origin component
 * @param d direction component
 * @param lo slab low
 * @param hi slab high
 * @param t interval, {near, far}
 * @return false when the axis misses
 */
static bool clamp_slab(float o, float d, float lo, float hi, float *t) {
  if (fabsf(d) < 1e-6f)
    return o >= lo && o <= hi;
  float t1 = (lo - o) / d, t2 = (hi - o) / d;
  t[0] = fmaxf(t[0], fminf(t1, t2));
  t[1] = fminf(t[1], fmaxf(t1, t2));
  return t[0] <= t[1];
}

/**
 * @brief Clamp the interval by all three axes of a box
 *
 * @param b box
 * @param o origin
 * @param d direction
 * @param t interval
 * @return false when any axis misses
 */
static bool clamp_box(const hs_box_t *b, Vector3 o, Vector3 d, float *t) {
  bool ok = clamp_slab(o.x, d.x, b->min.x, b->max.x, t);
  ok = clamp_slab(o.y, d.y, b->min.y, b->max.y, t) && ok;
  ok = clamp_slab(o.z, d.z, b->min.z, b->max.z, t) && ok;
  return ok && t[0] <= t[1];
}

/**
 * @brief Nearest entry distance of a ray into a box
 *
 * @param b box
 * @param o origin
 * @param d direction
 * @param max maximum distance
 * @param t receives the distance
 *
 * @return true on a hit within the limit
 */
static bool hits_box(const hs_box_t *b, Vector3 o, Vector3 d, float max,
                     float *t) {
  float range[2] = {0.0f, max};
  if (!clamp_box(b, o, d, range))
    return false;
  *t = range[0];
  return true;
}

/**
 * @brief Keep the nearer of a hit and a box
 *
 * @param best best hit so far
 * @param b box
 * @param o origin
 * @param d direction
 *
 * @return the nearer hit
 */
static hs_hit_t consider(hs_hit_t best, const hs_box_t *b, Vector3 o,
                         Vector3 d) {
  float t;
  if (!hits_box(b, o, d, best.t, &t) || (best.hit && t >= best.t))
    return best;
  return (hs_hit_t){true, t, b->id, Vector3Add(o, Vector3Scale(d, t))};
}

hs_hit_t hs_cast(const hs_box_t *boxes, int count, Vector3 o, Vector3 d,
                 float max) {
  hs_hit_t best = {false, max, -1, {0}};
  for (int i = 0; i < count; ++i)
    best = consider(best, &boxes[i], o, d);
  return best;
}
