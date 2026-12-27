/**
 * @file collide3d.h
 * @brief Header for 3D collision tests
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

#ifndef COLLIDE3D_H
#define COLLIDE3D_H

#include "raylib.h"
#include <stdbool.h>

/**
 * @brief An axis-aligned box
 */
typedef struct {
  Vector3 min; // Lower corner.
  Vector3 max; // Upper corner.
} box_t;

/**
 * @brief A sphere collider
 */
typedef struct {
  Vector3 center; // Center.
  float radius;   // Radius.
} sphere_t;

/**
 * @brief Box from center and half size
 *
 * @param center center
 * @param half half size per axis
 * @return box
 */
box_t box_make(Vector3 center, Vector3 half);

/**
 * @brief Whether two boxes overlap
 *
 * @param a first box
 * @param b second box
 * @return true on overlap, touching counts
 */
bool box_overlap(box_t a, box_t b);

/**
 * @brief Whether a sphere overlaps a box
 *
 * @param s sphere
 * @param b box
 * @return true on overlap, touching counts
 */
bool sphere_box(sphere_t s, box_t b);

/**
 * @brief Ray-box intersection with the slab method
 *
 * @param origin ray origin
 * @param dir ray direction, need not be normalized
 * @param b box
 * @param tmin receives the entry distance when true is returned
 * @return true when the ray hits the box
 */
bool ray_box(Vector3 origin, Vector3 dir, box_t b, float *tmin);

/**
 * @brief First contact of a moving box with a still one
 *
 * @param a moving box at its start
 * @param move movement for this step
 * @param b still box
 * @param t receives the fraction of the move at contact, 0 to 1
 * @return true when the boxes touch during the move
 */
bool box_sweep(box_t a, Vector3 move, box_t b, float *t);

#endif // COLLIDE3D_H
