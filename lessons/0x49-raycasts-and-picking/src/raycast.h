/**
 * @file raycast.h
 * @brief Header for screen rays and picking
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

#ifndef RAYCAST_H
#define RAYCAST_H

#include "raylib.h"

/**
 * @brief A ray with a unit direction
 */
typedef struct {
  Vector3 origin; // Start point.
  Vector3 dir;    // Unit direction.
} ray_t;

/**
 * @brief Build the world ray through a screen point
 *
 * @param screen point in pixels, y down
 * @param size screen size in pixels
 * @param eye camera position
 * @param forward unit view direction
 * @param fovy vertical field of view in degrees
 * @return normalized ray
 */
ray_t ray_from_screen(Vector2 screen, Vector2 size, Vector3 eye,
                      Vector3 forward, float fovy);

/**
 * @brief One point along a ray
 *
 * @param r ray
 * @param t distance
 * @return origin + dir * t
 */
Vector3 ray_at(ray_t r, float t);

/**
 * @brief Intersect a ray with a sphere
 *
 * @param r ray with unit direction
 * @param c sphere center
 * @param rad sphere radius
 * @param t receives the nearest non-negative distance on a hit
 * @return true when the ray hits the sphere
 */
bool ray_sphere(ray_t r, Vector3 c, float rad, float *t);

/**
 * @brief Intersect a ray with a horizontal plane
 *
 * @param r ray
 * @param y plane height
 * @param hit receives the intersection on a hit
 * @return true when the ray hits the plane in front
 */
bool ray_ground(ray_t r, float y, Vector3 *hit);

/**
 * @brief Index of the nearest sphere hit by a ray
 *
 * @param r ray
 * @param centers sphere centers
 * @param radii sphere radii
 * @param n count
 * @param tbest receives the hit distance, or a huge value when none
 * @return index, or -1 on a miss
 */
int pick_nearest(ray_t r, const Vector3 *centers, const float *radii, int n,
                 float *tbest);

#endif // RAYCAST_H
