/**
 * @file frustum.h
 * @brief Header for the view frustum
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

#ifndef FRUSTUM_H
#define FRUSTUM_H

#include "raylib.h"
#include <stdbool.h>

// Planes in a frustum.
#define FRUSTUM_PLANES 6

/**
 * @brief A half-space: inside where n . p + d >= 0
 */
typedef struct {
  Vector3 n; // Unit normal pointing inward.
  float d;   // Offset.
} plane_t;

/**
 * @brief Six inward planes
 */
typedef struct {
  plane_t planes[FRUSTUM_PLANES]; // Near, far, left, right, bottom, top.
} frustum_t;

/**
 * @brief Build a plane through a point with an inward normal
 *
 * @param normal inward direction, any length
 * @param point point on the plane
 * @return normalized plane
 */
plane_t plane_make(Vector3 normal, Vector3 point);

/**
 * @brief Signed distance from a point to a plane
 *
 * @param pl plane
 * @param p point
 * @return positive inside
 */
float plane_distance(const plane_t *pl, Vector3 p);

/**
 * @brief Build the frustum of a perspective camera
 *
 * @param fr frustum
 * @param eye camera position
 * @param forward view direction
 * @param fovy vertical field of view in degrees
 * @param aspect width divided by height
 * @param near near distance
 * @param far far distance
 * @return none
 */
void frustum_from_camera(frustum_t *fr, Vector3 eye, Vector3 forward,
                         float fovy, float aspect, float near, float far);

/**
 * @brief Whether a sphere may be visible
 *
 * Conservative: true when it intersects or is inside, false only when
 * fully outside one plane.
 *
 * @param fr frustum
 * @param c center
 * @param r radius
 * @return true when not fully outside
 */
bool frustum_sphere(const frustum_t *fr, Vector3 c, float r);

/**
 * @brief Whether an axis-aligned box may be visible
 *
 * @param fr frustum
 * @param min lower corner
 * @param max upper corner
 * @return true when not fully outside
 */
bool frustum_box(const frustum_t *fr, Vector3 min, Vector3 max);

#endif // FRUSTUM_H
