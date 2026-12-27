/**
 * @file quad_test.c
 * @brief Tests for wall and floor quads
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

#include "quad.h"
#include "raymath.h"
#include <assert.h>
#include <math.h>

// Tolerance for float comparisons.
#define EPS 0.001f

/**
 * @brief A wall spans from the floor line up to the height
 *
 * @param none
 * @return none
 */
static void test_wall_corners(void) {
  quad_t q = quad_wall((Vector2){0, 0}, (Vector2){4, 0}, 3.0f, 1.0f);
  assert(q.corners[0].y == 0.0f && q.corners[1].y == 0.0f);
  assert(q.corners[2].y == 3.0f && q.corners[3].y == 3.0f);
  assert(fabsf(q.corners[1].x - 4.0f) < EPS);
}

/**
 * @brief A wall along +x faces +z
 *
 * @param none
 * @return none
 */
static void test_wall_normal(void) {
  quad_t q = quad_wall((Vector2){0, 0}, (Vector2){1, 0}, 2.0f, 1.0f);
  Vector3 n = quad_normal(&q);
  assert(fabsf(n.z - 1.0f) < EPS && fabsf(n.y) < EPS);
}

/**
 * @brief UVs repeat proportional to length and height
 *
 * @param none
 * @return none
 */
static void test_wall_uv(void) {
  quad_t q = quad_wall((Vector2){0, 0}, (Vector2){4, 0}, 2.0f, 2.0f);
  assert(fabsf(q.uvs[1].x - 2.0f) < EPS);
  assert(fabsf(q.uvs[0].y - 1.0f) < EPS && fabsf(q.uvs[1].y - 1.0f) < EPS);
  assert(fabsf(q.uvs[2].y) < EPS && fabsf(q.uvs[3].y) < EPS);
}

/**
 * @brief A floor faces up and covers the rectangle
 *
 * @param none
 * @return none
 */
static void test_floor(void) {
  quad_t q = quad_floor((Rectangle){0, 0, 4, 2}, 1.0f, 1.0f);
  Vector3 n = quad_normal(&q);
  assert(fabsf(n.y - 1.0f) < EPS);
  assert(q.corners[0].y == 1.0f && q.corners[3].y == 1.0f);
  assert(fabsf(q.uvs[2].x - 4.0f) < EPS && fabsf(q.uvs[2].y - 2.0f) < EPS);
}

/**
 * @brief A zero-length wall has no normal
 *
 * @param none
 * @return none
 */
static void test_degenerate(void) {
  quad_t q = quad_wall((Vector2){2, 2}, (Vector2){2, 2}, 2.0f, 1.0f);
  Vector3 n = quad_normal(&q);
  assert(n.x == 0.0f && n.y == 0.0f && n.z == 0.0f);
}

int main(void) {
  test_wall_corners(), test_wall_normal();
  test_wall_uv(), test_floor(), test_degenerate();
  return 0;
}
