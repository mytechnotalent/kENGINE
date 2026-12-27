/**
 * @file billboard_test.c
 * @brief Tests for camera-facing quad math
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

#include "billboard.h"
#include "raymath.h"
#include <assert.h>

// Tolerance for float comparisons.
#define EPS 0.001f

/**
 * @brief The quad is centered on its anchor
 *
 * @param none
 * @return none
 */
static void test_center(void) {
  quad_t q = billboard_quad((Vector3){0, 0, 5}, (Vector3){1, 2, 3}, 2.0f);
  Vector3 sum = {0};
  for (int i = 0; i < QUAD_CORNERS; ++i)
    sum = Vector3Add(sum, q.corners[i]);
  sum = Vector3Scale(sum, 1.0f / QUAD_CORNERS);
  assert(Vector3Distance(sum, (Vector3){1, 2, 3}) < EPS);
}

/**
 * @brief Every corner lies in the plane facing the eye
 *
 * @param none
 * @return none
 */
static void test_plane(void) {
  Vector3 eye = {0, 0, 5}, at = {1, 2, 3};
  Vector3 f = Vector3Normalize(Vector3Subtract(at, eye));
  quad_t q = billboard_quad(eye, at, 2.0f);
  for (int i = 0; i < QUAD_CORNERS; ++i)
    assert(fabsf(Vector3DotProduct(Vector3Subtract(q.corners[i], at), f)) <
           EPS);
}

/**
 * @brief The quad's edges have the requested size
 *
 * @param none
 * @return none
 */
static void test_size(void) {
  quad_t q = billboard_quad((Vector3){0, 0, 5}, (Vector3){0, 0, 0}, 2.0f);
  assert(fabsf(Vector3Distance(q.corners[0], q.corners[1]) - 2.0f) < EPS);
  assert(fabsf(Vector3Distance(q.corners[0], q.corners[3]) - 2.0f) < EPS);
}

/**
 * @brief Frame rectangles come from a row-major sheet
 *
 * @param none
 * @return none
 */
static void test_frame(void) {
  Rectangle r = billboard_frame(3, 8, 32, 32);
  assert(r.x == 96 && r.y == 0 && r.width == 32 && r.height == 32);
  r = billboard_frame(9, 8, 32, 32);
  assert(r.x == 32 && r.y == 32);
}

/**
 * @brief Rotation frames follow the eye around the actor
 *
 * @param none
 * @return none
 */
static void test_rotation(void) {
  Vector3 at = {0, 0, 0};
  assert(billboard_rotation((Vector3){0, 0, 10}, at, 8) == 0);
  assert(billboard_rotation((Vector3){10, 0, 0}, at, 8) == 2);
  assert(billboard_rotation((Vector3){0, 0, -10}, at, 8) == 4);
  assert(billboard_rotation((Vector3){-10, 0, 0}, at, 8) == 6);
  assert(billboard_rotation((Vector3){1, 0, 0}, at, 0) == 0);
}

/**
 * @brief Above, below or at the center the quad keeps its size and is flat
 *
 * @param eye camera position
 * @return none
 */
static void check_degenerate(Vector3 eye) {
  quad_t q = billboard_quad(eye, (Vector3){1, 2, 3}, 2.0f);
  for (int i = 0; i < QUAD_CORNERS; ++i) {
    Vector3 a = q.corners[i], b = q.corners[(i + 1) % QUAD_CORNERS];
    assert(fabsf(Vector3Distance(a, b) - 2.0f) < EPS);
  }
}

/**
 * @brief The quad never collapses, wherever the eye is
 *
 * @param none
 * @return none
 */
static void test_vertical(void) {
  check_degenerate((Vector3){1, 9, 3});
  check_degenerate((Vector3){1, -9, 3});
  check_degenerate((Vector3){1, 2, 3});
}

/**
 * @brief A sprite stands on its feet
 *
 * @param none
 * @return none
 */
static void test_stand(void) {
  Vector3 c = billboard_center((Vector3){4, 0, 5}, 1.5f);
  assert(c.x == 4 && c.y == 0.75f && c.z == 5);
}

int main(void) {
  test_center(), test_plane();
  test_size(), test_frame(), test_rotation();
  test_vertical(), test_stand();
  return 0;
}
