/**
 * @file raycast.c
 * @brief Screen rays and picking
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

#include "raycast.h"
#include "raymath.h"
#include <math.h>

/**
 * @brief Camera right and up from a forward vector
 *
 * @param forward view direction
 * @param right receives the right vector
 * @param up receives the up vector
 * @return none
 */
static void basis(Vector3 forward, Vector3 *right, Vector3 *up) {
  *right = Vector3Normalize(Vector3CrossProduct(forward, (Vector3){0, 1, 0}));
  *up = Vector3CrossProduct(*right, Vector3Normalize(forward));
}

/**
 * @brief Direction through a screen point, before normalization
 *
 * @param screen point in pixels
 * @param size screen size
 * @param right camera right
 * @param up camera up
 * @param fwd unit forward
 * @param ty vertical half-extent at distance 1
 * @return direction
 */
static Vector3 screen_dir(Vector2 screen, Vector2 size, Vector3 right,
                          Vector3 up, Vector3 fwd, float ty) {
  float aspect = size.x / size.y;
  float nx = 2.0f * screen.x / size.x - 1.0f;
  float ny = 1.0f - 2.0f * screen.y / size.y;
  return Vector3Add(fwd, Vector3Add(Vector3Scale(right, nx * ty * aspect),
                                    Vector3Scale(up, ny * ty)));
}

ray_t ray_from_screen(Vector2 screen, Vector2 size, Vector3 eye,
                      Vector3 forward, float fovy) {
  Vector3 right, up;
  basis(forward, &right, &up);
  float ty = tanf(fovy * DEG2RAD * 0.5f);
  Vector3 dir = screen_dir(screen, size, right, up, forward, ty);
  return (ray_t){eye, Vector3Normalize(dir)};
}

Vector3 ray_at(ray_t r, float t) {
  return Vector3Add(r.origin, Vector3Scale(r.dir, t));
}

/**
 * @brief Nearest non-negative root of t^2 + 2*b*t + c = 0
 *
 * @param b half the linear coefficient
 * @param c constant
 * @return distance, or -1 when there is none in front
 */
static float first_root(float b, float c) {
  float disc = b * b - c;
  if (disc < 0.0f)
    return -1.0f;
  float t = -b - sqrtf(disc);
  return t >= 0.0f ? t : -b + sqrtf(disc);
}

bool ray_sphere(ray_t r, Vector3 c, float rad, float *t) {
  Vector3 m = Vector3Subtract(r.origin, c);
  *t = first_root(Vector3DotProduct(m, r.dir),
                  Vector3DotProduct(m, m) - rad * rad);
  return *t >= 0.0f;
}

bool ray_ground(ray_t r, float y, Vector3 *hit) {
  float t = fabsf(r.dir.y) < 0.0001f ? -1.0f : (y - r.origin.y) / r.dir.y;
  if (t < 0.0f)
    return false;
  *hit = ray_at(r, t);
  return true;
}

/**
 * @brief Consider one sphere for the pick
 *
 * @param r ray
 * @param i sphere index
 * @param c sphere center
 * @param rad sphere radius
 * @param best best index so far, updated
 * @param tbest best distance so far, updated
 * @return none
 */
static void try_pick(ray_t r, int i, Vector3 c, float rad, int *best,
                     float *tbest) {
  float t;
  if (ray_sphere(r, c, rad, &t) && t < *tbest)
    *best = i, *tbest = t;
}

int pick_nearest(ray_t r, const Vector3 *centers, const float *radii, int n,
                 float *tbest) {
  *tbest = 1e9f;
  int best = -1;
  for (int i = 0; i < n; ++i)
    try_pick(r, i, centers[i], radii[i], &best, tbest);
  return best;
}
