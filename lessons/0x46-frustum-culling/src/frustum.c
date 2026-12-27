/**
 * @file frustum.c
 * @brief The view frustum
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

#include "frustum.h"
#include "raymath.h"
#include <math.h>

/**
 * @brief Orthonormal camera basis
 */
typedef struct {
  Vector3 fwd;   // View direction.
  Vector3 right; // Right direction.
  Vector3 up;    // Up direction.
} basis_t;

/**
 * @brief Build a basis from a forward vector
 *
 * @param forward view direction
 * @return basis
 */
static basis_t basis_make(Vector3 forward) {
  basis_t b;
  b.fwd = Vector3Normalize(forward);
  b.right = Vector3Normalize(Vector3CrossProduct(b.fwd, (Vector3){0, 1, 0}));
  b.up = Vector3CrossProduct(b.right, b.fwd);
  return b;
}

plane_t plane_make(Vector3 normal, Vector3 point) {
  plane_t p;
  p.n = Vector3Normalize(normal);
  p.d = -Vector3DotProduct(p.n, point);
  return p;
}

float plane_distance(const plane_t *pl, Vector3 p) {
  return Vector3DotProduct(pl->n, p) + pl->d;
}

/**
 * @brief Near and far planes
 *
 * @param fr frustum
 * @param eye camera position
 * @param b basis
 * @param near near distance
 * @param far far distance
 * @return none
 */
static void depth_planes(frustum_t *fr, Vector3 eye, const basis_t *b,
                         float near, float far) {
  Vector3 front = Vector3Add(eye, Vector3Scale(b->fwd, near));
  Vector3 back = Vector3Add(eye, Vector3Scale(b->fwd, far));
  fr->planes[0] = plane_make(b->fwd, front);
  fr->planes[1] = plane_make(Vector3Negate(b->fwd), back);
}

/**
 * @brief Store a pair of opposite side planes
 *
 * @param fr frustum
 * @param eye camera position
 * @param axis right or up
 * @param fwd forward
 * @param t tangent
 * @param slot first plane index
 * @return none
 */
static void pair_planes(frustum_t *fr, Vector3 eye, Vector3 axis, Vector3 fwd,
                        float t, int slot) {
  Vector3 a = Vector3Add(axis, Vector3Scale(fwd, t));
  Vector3 b = Vector3Subtract(Vector3Scale(fwd, t), axis);
  fr->planes[slot] = plane_make(a, eye);
  fr->planes[slot + 1] = plane_make(b, eye);
}

/**
 * @brief Four side planes through the eye
 *
 * @param fr frustum
 * @param eye camera position
 * @param b basis
 * @param tx horizontal tangent
 * @param ty vertical tangent
 * @return none
 */
static void side_planes(frustum_t *fr, Vector3 eye, const basis_t *b, float tx,
                        float ty) {
  pair_planes(fr, eye, b->right, b->fwd, tx, 2);
  pair_planes(fr, eye, b->up, b->fwd, ty, 4);
}

void frustum_from_camera(frustum_t *fr, Vector3 eye, Vector3 forward,
                         float fovy, float aspect, float near, float far) {
  basis_t b = basis_make(forward);
  float ty = tanf(fovy * 0.5f * DEG2RAD), tx = ty * aspect;
  depth_planes(fr, eye, &b, near, far);
  side_planes(fr, eye, &b, tx, ty);
}

bool frustum_sphere(const frustum_t *fr, Vector3 c, float r) {
  for (int i = 0; i < FRUSTUM_PLANES; ++i)
    if (plane_distance(&fr->planes[i], c) < -r)
      return false;
  return true;
}

/**
 * @brief Box corner farthest along a plane normal
 *
 * @param pl plane
 * @param min lower corner
 * @param max upper corner
 * @return corner
 */
static Vector3 far_corner(const plane_t *pl, Vector3 min, Vector3 max) {
  return (Vector3){pl->n.x >= 0 ? max.x : min.x, pl->n.y >= 0 ? max.y : min.y,
                   pl->n.z >= 0 ? max.z : min.z};
}

bool frustum_box(const frustum_t *fr, Vector3 min, Vector3 max) {
  for (int i = 0; i < FRUSTUM_PLANES; ++i)
    if (plane_distance(&fr->planes[i], far_corner(&fr->planes[i], min, max)) <
        0.0f)
      return false;
  return true;
}
