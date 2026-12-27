/**
 * @file mathx_test.c
 * @brief Tests for the extra math helpers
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
#include <assert.h>
#include <math.h>

// Tolerance for float comparisons.
#define EPS 0.001f

/**
 * @brief Interpolation hits the ends and the middle
 *
 * @param none
 * @return none
 */
static void test_lerp(void) {
  assert(mathx_lerp(10.0f, 20.0f, 0.0f) == 10.0f);
  assert(mathx_lerp(10.0f, 20.0f, 1.0f) == 20.0f);
  assert(mathx_lerp(10.0f, 20.0f, 0.5f) == 15.0f);
}

/**
 * @brief Inverse interpolation and its degenerate case
 *
 * @param none
 * @return none
 */
static void test_inv_lerp(void) {
  assert(mathx_inv_lerp(15.0f, 10.0f, 20.0f) == 0.5f);
  assert(mathx_inv_lerp(7.0f, 3.0f, 3.0f) == 0.0f);
}

/**
 * @brief Remap moves between ranges
 *
 * @param none
 * @return none
 */
static void test_remap(void) {
  assert(mathx_remap(5.0f, 0.0f, 10.0f, 100.0f, 200.0f) == 150.0f);
}

/**
 * @brief Smoothstep clamps and eases
 *
 * @param none
 * @return none
 */
static void test_smooth(void) {
  assert(mathx_smoothstep(0.0f) == 0.0f);
  assert(mathx_smoothstep(1.0f) == 1.0f);
  assert(mathx_smoothstep(0.5f) == 0.5f);
  assert(mathx_smoothstep(-3.0f) == 0.0f && mathx_smoothstep(3.0f) == 1.0f);
}

/**
 * @brief Angles wrap into [-pi, pi)
 *
 * @param none
 * @return none
 */
static void test_wrap(void) {
  assert(mathx_wrap_angle(0.0f) == 0.0f);
  assert(fabsf(mathx_wrap_angle(1.5f * PI) + PI / 2.0f) < EPS);
  assert(fabsf(mathx_wrap_angle(-1.5f * PI) - PI / 2.0f) < EPS);
  assert(fabsf(mathx_wrap_angle(PI) + PI) < EPS);
}

/**
 * @brief Huge and broken angles return at once and stay in range
 *
 * @param none
 * @return none
 */
static void test_wrap_huge(void) {
  const float big[4] = {1e6f, -1e6f, 3e8f, -1e30f};
  for (int i = 0; i < 4; ++i)
    assert(fabsf(mathx_wrap_angle(big[i])) <= PI);
  assert(mathx_wrap_angle(INFINITY) == 0.0f);
  assert(mathx_wrap_angle(NAN) == 0.0f);
}

/**
 * @brief Angle interpolation takes the short way
 *
 * @param none
 * @return none
 */
static void test_lerp_angle(void) {
  assert(fabsf(mathx_lerp_angle(0.0f, PI / 2.0f, 0.5f) - PI / 4.0f) < EPS);
  assert(fabsf(mathx_lerp_angle(3.0f, -3.0f, 0.5f) - PI) < EPS);
}

/**
 * @brief Normalize handles a real vector and zero
 *
 * @param none
 * @return none
 */
static void test_normalize(void) {
  Vector3 v = mathx_normalize((Vector3){3, 4, 0});
  assert(fabsf(v.x - 0.6f) < EPS && fabsf(v.y - 0.8f) < EPS);
  Vector3 z = mathx_normalize((Vector3){0, 0, 0});
  assert(z.x == 0.0f && z.y == 0.0f && z.z == 0.0f);
}

/**
 * @brief Reflection flips the component along the normal
 *
 * @param none
 * @return none
 */
static void test_reflect(void) {
  Vector3 r = mathx_reflect((Vector3){1, -1, 0}, (Vector3){0, 1, 0});
  assert(fabsf(r.x - 1.0f) < EPS && fabsf(r.y - 1.0f) < EPS);
}

/**
 * @brief Ray-plane hit in front
 *
 * @param none
 * @return none
 */
static void test_ray_plane(void) {
  float t = 0.0f;
  assert(mathx_ray_plane((Vector3){0, 1, 0}, (Vector3){0, -1, 0},
                         (Vector3){0, 1, 0}, 0.0f, &t) &&
         fabsf(t - 1.0f) < EPS);
}

/**
 * @brief Parallel and backward rays miss the plane
 *
 * @param none
 * @return none
 */
static void test_ray_plane_rejects(void) {
  float t = 0.0f;
  assert(!mathx_ray_plane((Vector3){0, 1, 0}, (Vector3){1, 0, 0},
                          (Vector3){0, 1, 0}, 0.0f, &t));
  assert(!mathx_ray_plane((Vector3){0, 1, 0}, (Vector3){0, 1, 0},
                          (Vector3){0, 1, 0}, 0.0f, &t));
}

/**
 * @brief Ray-sphere hit from outside
 *
 * @param none
 * @return none
 */
static void test_ray_sphere(void) {
  float t = 0.0f;
  assert(mathx_ray_sphere((Vector3){0, 0, -5}, (Vector3){0, 0, 1},
                          (Vector3){0, 0, 0}, 1.0f, &t) &&
         fabsf(t - 4.0f) < EPS);
}

/**
 * @brief A ray beside the sphere misses
 *
 * @param none
 * @return none
 */
static void test_ray_sphere_miss(void) {
  float t = 0.0f;
  assert(!mathx_ray_sphere((Vector3){0, 0, -5}, (Vector3){0, 1, 0},
                           (Vector3){0, 0, 0}, 1.0f, &t));
}

/**
 * @brief A ray from inside exits through the surface
 *
 * @param none
 * @return none
 */
static void test_ray_sphere_inside(void) {
  float t = 0.0f;
  assert(mathx_ray_sphere((Vector3){0, 0, 0}, (Vector3){0, 0, 1},
                          (Vector3){0, 0, 0}, 1.0f, &t) &&
         fabsf(t - 1.0f) < EPS);
}

/**
 * @brief A sphere behind the ray's start is not a hit
 *
 * @param none
 * @return none
 */
static void test_ray_sphere_behind(void) {
  float t = 0.0f;
  assert(!mathx_ray_sphere((Vector3){0, 0, 5}, (Vector3){0, 0, 1},
                           (Vector3){0, 0, 0}, 1.0f, &t));
}

int main(void) {
  test_lerp(), test_inv_lerp(), test_remap(), test_smooth();
  test_wrap(), test_wrap_huge(), test_lerp_angle();
  test_normalize(), test_reflect(), test_ray_plane(), test_ray_plane_rejects();
  test_ray_sphere(), test_ray_sphere_miss();
  test_ray_sphere_inside(), test_ray_sphere_behind();
  return 0;
}
