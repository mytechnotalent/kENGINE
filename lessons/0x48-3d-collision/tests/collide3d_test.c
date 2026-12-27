/**
 * @file collide3d_test.c
 * @brief Tests for the 3D collision helpers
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

#include "collide3d.h"
#include <assert.h>
#include <math.h>

// Tolerance for float comparisons.
#define EPS 0.001f
// Unit box used by many cases.
static const box_t UNIT = {{-1, -1, -1}, {1, 1, 1}};

/**
 * @brief A box from center and half size has the right corners
 *
 * @param none
 * @return none
 */
static void test_make(void) {
  box_t b = box_make((Vector3){1, 2, 3}, (Vector3){1, 1, 1});
  assert(b.min.x == 0 && b.max.y == 3 && b.min.z == 2);
}

/**
 * @brief Overlap counts touching as a hit
 *
 * @param none
 * @return none
 */
static void test_overlap(void) {
  assert(box_overlap(UNIT, (box_t){{0.5f, 0, 0}, {2, 2, 2}}));
  assert(!box_overlap(UNIT, (box_t){{2, 0, 0}, {3, 2, 2}}));
  assert(box_overlap(UNIT, (box_t){{1, 0, 0}, {3, 2, 2}}));
}

/**
 * @brief Sphere-box overlap includes the corners
 *
 * @param none
 * @return none
 */
static void test_sphere(void) {
  assert(sphere_box((sphere_t){{0, 0, 0}, 0.5f}, UNIT));
  assert(sphere_box((sphere_t){{1.5f, 0, 0}, 0.6f}, UNIT));
  assert(!sphere_box((sphere_t){{1.5f, 0, 0}, 0.4f}, UNIT));
  assert(!sphere_box((sphere_t){{1.2f, 1.2f, 1.2f}, 0.2f}, UNIT));
  assert(sphere_box((sphere_t){{1.2f, 1.2f, 1.2f}, 0.4f}, UNIT));
}

/**
 * @brief A ray-box hit in front
 *
 * @param none
 * @return none
 */
static void test_ray(void) {
  float t = 0.0f;
  assert(ray_box((Vector3){-5, 0, 0}, (Vector3){1, 0, 0}, UNIT, &t));
  assert(fabsf(t - 4.0f) < EPS);
}

/**
 * @brief A ray starting inside hits at once
 *
 * @param none
 * @return none
 */
static void test_ray_inside(void) {
  float t = 0.0f;
  assert(ray_box((Vector3){0, 0, 0}, (Vector3){1, 0, 0}, UNIT, &t));
  assert(t == 0.0f);
}

/**
 * @brief Rays beside the box miss
 *
 * @param none
 * @return none
 */
static void test_ray_miss(void) {
  float t = 0.0f;
  assert(!ray_box((Vector3){-5, 5, 0}, (Vector3){1, 0, 0}, UNIT, &t));
  assert(!ray_box((Vector3){5, 5, 0}, (Vector3){0, 1, 0}, UNIT, &t));
}

/**
 * @brief A fast box cannot skip over a thin wall
 *
 * @param none
 * @return none
 */
static void test_sweep(void) {
  box_t body = box_make((Vector3){-5, 0, 0}, (Vector3){0.5f, 0.5f, 0.5f});
  box_t wall = box_make((Vector3){0, 0, 0}, (Vector3){0.1f, 2, 2});
  float t = 0.0f;
  assert(box_sweep(body, (Vector3){10, 0, 0}, wall, &t));
  assert(fabsf(t - 0.44f) < EPS);
  assert(!box_sweep(body, (Vector3){4, 0, 0}, wall, &t));
}

int main(void) {
  test_sweep(), test_make(), test_overlap();
  test_sphere(), test_ray();
  test_ray_inside(), test_ray_miss();
  return 0;
}
