/**
 * @file motion2d.h
 * @brief Header for 2D vector motion helpers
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

#ifndef MOTION2D_H
#define MOTION2D_H

#include "raylib.h"

// Lengths below this count as zero.
#define MOTION_EPSILON 0.0001f

/**
 * @brief A displacement split into direction and length
 */
typedef struct {
  Vector2 dir;  // Unit direction, zero when the input is zero.
  float length; // Length of the original vector.
} motion_t;

/**
 * @brief Split a vector into direction and length
 *
 * @param v vector
 * @return unit direction (or zero) and the original length
 */
motion_t motion_split(Vector2 v);

/**
 * @brief Move a point toward a target by at most a distance
 *
 * @param pos start point
 * @param target target point
 * @param distance maximum step
 * @return new point, never past the target
 */
Vector2 motion_seek(Vector2 pos, Vector2 target, float distance);

/**
 * @brief Dot product of two vectors
 *
 * @param a first vector
 * @param b second vector
 * @return dot product
 */
float motion_dot(Vector2 a, Vector2 b);

/**
 * @brief Whether a target lies inside a cone in front of a direction
 *
 * @param facing direction being looked in
 * @param offset vector from the viewer to the target
 * @param cos_half_angle cosine of half the cone angle
 * @return true when the target is inside
 */
bool motion_in_cone(Vector2 facing, Vector2 offset, float cos_half_angle);

#endif // MOTION2D_H
