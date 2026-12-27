/**
 * @file mathx.c
 * @brief Extra math helpers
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

#include "mathx.h"
#include "raylib.h"
#include <math.h>

// Pi and a small length that counts as zero.
#define MATHX_PI 3.14159265f
#define MATHX_EPS 0.0001f

/**
 * @brief Dot product of two 3D vectors
 *
 * @param a first vector
 * @param b second vector
 * @return dot product
 */
static float dot(Vector3 a, Vector3 b) {
  return a.x * b.x + a.y * b.y + a.z * b.z;
}

/**
 * @brief Nearest non-negative root of a*t^2 + 2*b*t + c = 0
 *
 * @param a quadratic coefficient
 * @param b half the linear coefficient
 * @param c constant
 * @return root, or -1 when there is none in front
 */
static float first_hit(float a, float b, float c) {
  float disc = b * b - a * c;
  if (disc < 0.0f)
    return -1.0f;
  float t = (-b - sqrtf(disc)) / a;
  return t >= 0.0f ? t : (-b + sqrtf(disc)) / a;
}

float mathx_lerp(float a, float b, float t) { return a + (b - a) * t; }

float mathx_inv_lerp(float v, float a, float b) {
  if (fabsf(b - a) < MATHX_EPS)
    return 0.0f;
  return (v - a) / (b - a);
}

float mathx_remap(float v, float in_lo, float in_hi, float out_lo,
                  float out_hi) {
  float t = mathx_inv_lerp(v, in_lo, in_hi);
  return mathx_lerp(out_lo, out_hi, t);
}

float mathx_smoothstep(float t) {
  t = t < 0.0f ? 0.0f : (t > 1.0f ? 1.0f : t);
  return t * t * (3.0f - 2.0f * t);
}

float mathx_wrap_angle(float a) {
  if (!isfinite(a))
    return 0.0f;
  a = fmodf(a, 2.0f * MATHX_PI);
  if (a >= MATHX_PI)
    return a - 2.0f * MATHX_PI;
  return a < -MATHX_PI ? a + 2.0f * MATHX_PI : a;
}

float mathx_lerp_angle(float a, float b, float t) {
  return a + mathx_wrap_angle(b - a) * t;
}

Vector3 mathx_normalize(Vector3 v) {
  float len = sqrtf(dot(v, v));
  if (len < MATHX_EPS)
    return (Vector3){0, 0, 0};
  return (Vector3){v.x / len, v.y / len, v.z / len};
}

Vector3 mathx_reflect(Vector3 d, Vector3 n) {
  float k = 2.0f * dot(d, n);
  return (Vector3){d.x - n.x * k, d.y - n.y * k, d.z - n.z * k};
}

bool mathx_ray_plane(Vector3 o, Vector3 d, Vector3 n, float dist, float *t) {
  float den = dot(d, n);
  if (fabsf(den) < MATHX_EPS)
    return false;
  *t = (dist - dot(o, n)) / den;
  return *t >= 0.0f;
}

bool mathx_ray_sphere(Vector3 o, Vector3 d, Vector3 c, float r, float *t) {
  Vector3 m = {o.x - c.x, o.y - c.y, o.z - c.z};
  *t = first_hit(dot(d, d), dot(m, d), dot(m, m) - r * r);
  return *t >= 0.0f;
}
