/**
 * @file mathx.h
 * @brief Header for extra math helpers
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

#ifndef MATHX_H
#define MATHX_H

#include "raylib.h"

/**
 * @brief Linear interpolation, extrapolating outside 0..1
 *
 * @param a value at t = 0
 * @param b value at t = 1
 * @param t fraction
 * @return interpolated value
 */
float mathx_lerp(float a, float b, float t);

/**
 * @brief Fraction of v between a and b
 *
 * @param v value
 * @param a start
 * @param b end
 * @return fraction, 0 when a equals b
 */
float mathx_inv_lerp(float v, float a, float b);

/**
 * @brief Map a value from one range to another
 *
 * @param v value
 * @param in_lo input start
 * @param in_hi input end
 * @param out_lo output start
 * @param out_hi output end
 * @return mapped value
 */
float mathx_remap(float v, float in_lo, float in_hi, float out_lo,
                  float out_hi);

/**
 * @brief Ease 0..1 with a smooth start and end
 *
 * @param t fraction, clamped to 0..1
 * @return eased fraction
 */
float mathx_smoothstep(float t);

/**
 * @brief Wrap an angle into [-pi, pi)
 *
 * @param a angle in radians
 * @return wrapped angle
 */
float mathx_wrap_angle(float a);

/**
 * @brief Interpolate angles the short way around
 *
 * @param a start angle
 * @param b end angle
 * @param t fraction
 * @return interpolated angle
 */
float mathx_lerp_angle(float a, float b, float t);

/**
 * @brief Normalize a vector, returning zero for a zero vector
 *
 * @param v vector
 * @return unit vector, or zero
 */
Vector3 mathx_normalize(Vector3 v);

/**
 * @brief Reflect a direction off a surface
 *
 * @param d incoming direction
 * @param n unit surface normal
 * @return reflected direction
 */
Vector3 mathx_reflect(Vector3 d, Vector3 n);

/**
 * @brief Intersect a ray with a plane
 *
 * @param o ray origin
 * @param d ray direction
 * @param n plane unit normal
 * @param dist plane distance from the origin along n
 * @param t receives the hit distance when true is returned
 * @return true when the ray hits the plane in front
 */
bool mathx_ray_plane(Vector3 o, Vector3 d, Vector3 n, float dist, float *t);

/**
 * @brief Intersect a ray with a sphere
 *
 * @param o ray origin
 * @param d ray direction
 * @param c sphere center
 * @param r sphere radius
 * @param t receives the hit distance when true is returned
 * @return true when the ray hits the sphere
 */
bool mathx_ray_sphere(Vector3 o, Vector3 d, Vector3 c, float r, float *t);

#endif // MATHX_H
