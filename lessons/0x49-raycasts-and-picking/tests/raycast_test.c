/**
 * @file raycast_test.c
 * @brief Tests for screen rays and picking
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

#include "raycast.h"
#include "raymath.h"
#include <assert.h>
#include <math.h>

// Tolerance for float comparisons.
#define EPS 0.001f
// Screen used by every case.
static const Vector2 SIZE = {800, 450};

/**
 * @brief The screen center looks straight ahead
 *
 * @param none
 * @return none
 */
static void test_center(void) {
  ray_t r = ray_from_screen((Vector2){400, 225}, SIZE, (Vector3){0, 0, 0},
                            (Vector3){0, 0, -1}, 60.0f);
  assert(fabsf(r.dir.x) < EPS && fabsf(r.dir.y) < EPS);
  assert(fabsf(r.dir.z + 1.0f) < EPS);
}

/**
 * @brief Edges lean right and up, and the direction is unit length
 *
 * @param none
 * @return none
 */
static void test_edges(void) {
  ray_t right = ray_from_screen((Vector2){800, 225}, SIZE, (Vector3){0},
                                (Vector3){0, 0, -1}, 60.0f);
  ray_t top = ray_from_screen((Vector2){400, 0}, SIZE, (Vector3){0},
                              (Vector3){0, 0, -1}, 60.0f);
  assert(right.dir.x > 0.0f && top.dir.y > 0.0f);
  assert(fabsf(Vector3Length(right.dir) - 1.0f) < EPS);
}

/**
 * @brief Sphere hits, misses and handles an origin inside
 *
 * @param none
 * @return none
 */
static void test_sphere(void) {
  ray_t r = {{0, 0, -5}, {0, 0, 1}};
  float t = 0.0f;
  assert(ray_sphere(r, (Vector3){0, 0, 0}, 1.0f, &t) && fabsf(t - 4.0f) < EPS);
  assert(!ray_sphere((ray_t){{0, 5, -5}, {0, 0, 1}}, (Vector3){0}, 1.0f, &t));
  assert(ray_sphere((ray_t){{0, 0, 0}, {0, 0, 1}}, (Vector3){0}, 1.0f, &t) &&
         fabsf(t - 1.0f) < EPS);
}

/**
 * @brief The ground plane is hit only when looking down at it
 *
 * @param none
 * @return none
 */
static void test_ground(void) {
  Vector3 hit;
  assert(ray_ground((ray_t){{0, 2, 0}, {0, -1, 0}}, 0.0f, &hit) &&
         fabsf(hit.y) < EPS);
  assert(!ray_ground((ray_t){{0, 2, 0}, {0, 1, 0}}, 0.0f, &hit));
  assert(!ray_ground((ray_t){{0, 2, 0}, {1, 0, 0}}, 0.0f, &hit));
}

/**
 * @brief The nearest sphere wins
 *
 * @param none
 * @return none
 */
static void test_pick(void) {
  Vector3 centers[2] = {{0, 0, -3}, {0, 0, -6}};
  float radii[2] = {0.5f, 0.5f};
  float t = 0.0f;
  ray_t r = {{0, 0, 0}, {0, 0, -1}};
  assert(pick_nearest(r, centers, radii, 2, &t) == 0);
  assert(fabsf(t - 2.5f) < EPS);
}

int main(void) {
  test_center(), test_edges();
  test_sphere(), test_ground(), test_pick();
  return 0;
}
