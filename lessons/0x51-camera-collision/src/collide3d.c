/**
 * @file collide3d.c
 * @brief 3D collision tests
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

#include "collide3d.h"
#include "raymath.h"
#include <math.h>

box_t box_make(Vector3 center, Vector3 half) {
  return (box_t){Vector3Subtract(center, half), Vector3Add(center, half)};
}

bool box_overlap(box_t a, box_t b) {
  return a.min.x <= b.max.x && b.min.x <= a.max.x && a.min.y <= b.max.y &&
         b.min.y <= a.max.y && a.min.z <= b.max.z && b.min.z <= a.max.z;
}

/**
 * @brief Closest point of a box to a point
 *
 * @param p point
 * @param b box
 * @return closest point
 */
static Vector3 closest(Vector3 p, box_t b) {
  return (Vector3){Clamp(p.x, b.min.x, b.max.x), Clamp(p.y, b.min.y, b.max.y),
                   Clamp(p.z, b.min.z, b.max.z)};
}

bool sphere_box(sphere_t s, box_t b) {
  Vector3 c = closest(s.center, b);
  return Vector3DistanceSqr(c, s.center) <= s.radius * s.radius;
}

/**
 * @brief Clip one axis range against a slab
 *
 * @param o origin on the axis
 * @param d direction on the axis
 * @param lo slab start
 * @param hi slab end
 * @param t0 entry distance, updated
 * @param t1 exit distance, updated
 * @return false when the slab is missed
 */
static bool slab(float o, float d, float lo, float hi, float *t0, float *t1) {
  if (fabsf(d) < 0.0001f)
    return o >= lo && o <= hi;
  float a = (lo - o) / d, b = (hi - o) / d;
  float near = fminf(a, b), far = fmaxf(a, b);
  *t0 = fmaxf(*t0, near), *t1 = fminf(*t1, far);
  return *t0 <= *t1;
}

bool ray_box(Vector3 origin, Vector3 dir, box_t b, float *tmin) {
  float t0 = 0.0f, t1 = 1e30f;
  if (!slab(origin.x, dir.x, b.min.x, b.max.x, &t0, &t1) ||
      !slab(origin.y, dir.y, b.min.y, b.max.y, &t0, &t1) ||
      !slab(origin.z, dir.z, b.min.z, b.max.z, &t0, &t1))
    return false;
  return *tmin = t0, true;
}

bool box_sweep(box_t a, Vector3 move, box_t b, float *t) {
  Vector3 half = Vector3Scale(Vector3Subtract(a.max, a.min), 0.5f);
  Vector3 center = Vector3Add(a.min, half);
  box_t grown = {Vector3Subtract(b.min, half), Vector3Add(b.max, half)};
  return ray_box(center, move, grown, t) && *t <= 1.0f;
}
