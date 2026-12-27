/**
 * @file frustum_test.c
 * @brief Tests for the view frustum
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
#include <assert.h>
#include <math.h>

// Tolerance for float comparisons.
#define EPS 0.001f

/**
 * @brief A frustum looking down -z with a 90 degree field of view
 *
 * @param fr receives the frustum
 * @return none
 */
static void make(frustum_t *fr) {
  frustum_from_camera(fr, (Vector3){0, 0, 0}, (Vector3){0, 0, -1}, 90.0f, 1.0f,
                      1.0f, 10.0f);
}

/**
 * @brief Planes normalize their normal and measure signed distance
 *
 * @param none
 * @return none
 */
static void test_plane(void) {
  plane_t pl = plane_make((Vector3){0, 2, 0}, (Vector3){0, 1, 0});
  assert(fabsf(pl.n.y - 1.0f) < EPS && fabsf(pl.d + 1.0f) < EPS);
  assert(fabsf(plane_distance(&pl, (Vector3){5, 3, 0}) - 2.0f) < EPS);
  assert(plane_distance(&pl, (Vector3){0, 0, 0}) < 0.0f);
}

/**
 * @brief Spheres inside and behind the frustum
 *
 * @param none
 * @return none
 */
static void test_sphere(void) {
  frustum_t fr;
  make(&fr);
  assert(frustum_sphere(&fr, (Vector3){0, 0, -5}, 0.5f));
  assert(!frustum_sphere(&fr, (Vector3){0, 0, 5}, 0.5f));
}

/**
 * @brief Spheres too near or too far are outside
 *
 * @param none
 * @return none
 */
static void test_sphere_near_far(void) {
  frustum_t fr;
  make(&fr);
  assert(!frustum_sphere(&fr, (Vector3){0, 0, -0.5f}, 0.2f));
  assert(!frustum_sphere(&fr, (Vector3){0, 0, -20}, 0.5f));
}

/**
 * @brief Spheres straddling a side plane
 *
 * @param none
 * @return none
 */
static void test_sphere_sides(void) {
  frustum_t fr;
  make(&fr);
  assert(frustum_sphere(&fr, (Vector3){4.8f, 0, -5}, 0.5f));
  assert(!frustum_sphere(&fr, (Vector3){6, 0, -5}, 0.5f));
}

/**
 * @brief A camera turned around sees the other side
 *
 * @param none
 * @return none
 */
static void test_turned(void) {
  frustum_t fr;
  frustum_from_camera(&fr, (Vector3){0, 0, 0}, (Vector3){0, 0, 1}, 90.0f, 1.0f,
                      1.0f, 10.0f);
  assert(frustum_sphere(&fr, (Vector3){0, 0, 5}, 0.5f));
  assert(!frustum_sphere(&fr, (Vector3){0, 0, -5}, 0.5f));
}

/**
 * @brief Boxes inside, outside and straddling
 *
 * @param none
 * @return none
 */
static void test_box(void) {
  frustum_t fr;
  make(&fr);
  assert(frustum_box(&fr, (Vector3){-1, -1, -5}, (Vector3){1, 1, -4}));
  assert(!frustum_box(&fr, (Vector3){20, 20, 20}, (Vector3){21, 21, 21}));
  assert(frustum_box(&fr, (Vector3){-1, -1, -6}, (Vector3){1, 1, -4}));
}

/**
 * @brief A sphere inside a 60 degree view can be outside a 40 degree one
 *
 * @param none
 * @return none
 */
static void test_narrow(void) {
  frustum_t wide, narrow;
  Vector3 eye = {0}, fwd = {0, 0, -1}, c = {8.5f, 0, -10};
  frustum_from_camera(&wide, eye, fwd, 60.0f, 800.0f / 450.0f, 0.1f, 40.0f);
  frustum_from_camera(&narrow, eye, fwd, 40.0f, 800.0f / 450.0f, 0.1f, 40.0f);
  assert(frustum_sphere(&wide, c, 0.6f) && !frustum_sphere(&narrow, c, 0.6f));
}

int main(void) {
  test_plane(), test_sphere(), test_narrow();
  test_sphere_near_far(), test_sphere_sides();
  test_turned(), test_box();
  return 0;
}
