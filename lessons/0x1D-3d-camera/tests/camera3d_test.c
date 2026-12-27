/**
 * @file camera3d_test.c
 * @brief Tests for the yaw/pitch eye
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

#include "camera3d.h"
#include "raymath.h"
#include <assert.h>
#include <math.h>

// Tolerance for float comparisons.
#define EPS 0.001f

/**
 * @brief Yaw zero looks down -z and a quarter turn looks down +x
 *
 * @param none
 * @return none
 */
static void test_forward(void) {
  cam_t c = {{0, 0, 0}, 0.0f, 0.0f};
  Vector3 f = cam_forward(&c);
  assert(fabsf(f.x) < EPS && fabsf(f.y) < EPS && fabsf(f.z + 1.0f) < EPS);
  c.yaw = PI / 2.0f;
  f = cam_forward(&c);
  assert(fabsf(f.x - 1.0f) < EPS && fabsf(f.z) < EPS);
}

/**
 * @brief Forward and right are unit length and perpendicular
 *
 * @param none
 * @return none
 */
static void test_unit(void) {
  cam_t c = {{0, 0, 0}, 0.7f, 0.5f};
  assert(fabsf(Vector3Length(cam_forward(&c)) - 1.0f) < EPS);
  assert(fabsf(Vector3Length(cam_right(&c)) - 1.0f) < EPS);
  assert(fabsf(Vector3DotProduct(cam_forward(&c), cam_right(&c))) < EPS);
}

/**
 * @brief Pitch is clamped to 89 degrees both ways
 *
 * @param none
 * @return none
 */
static void test_pitch(void) {
  cam_t c = {{0, 0, 0}, 0.0f, 0.0f};
  cam_turn(&c, 0.0f, 10.0f);
  assert(fabsf(c.pitch - 89.0f * DEG2RAD) < EPS);
  cam_turn(&c, 0.0f, -20.0f);
  assert(fabsf(c.pitch + 89.0f * DEG2RAD) < EPS);
}

/**
 * @brief Moving forward and strafing follows the axes
 *
 * @param none
 * @return none
 */
static void test_move(void) {
  cam_t c = {{0, 0, 0}, 0.0f, 0.0f};
  cam_move(&c, 1.0f, 0.0f, 1.0f, 10.0f);
  assert(fabsf(c.pos.z + 10.0f) < EPS);
  cam_move(&c, 0.0f, 1.0f, 1.0f, 10.0f);
  assert(fabsf(c.pos.x - 10.0f) < EPS);
}

/**
 * @brief The raylib camera looks from the eye toward the target
 *
 * @param none
 * @return none
 */
static void test_view(void) {
  cam_t c = {{1, 2, 3}, 0.0f, 0.0f};
  Camera3D v = cam_view(&c, 60.0f);
  assert(v.position.x == 1 && v.position.y == 2 && v.position.z == 3);
  assert(fabsf(v.target.z - 2.0f) < EPS);
  assert(v.fovy == 60.0f && v.projection == CAMERA_PERSPECTIVE);
}

int main(void) {
  test_forward(), test_unit();
  test_pitch(), test_move(), test_view();
  return 0;
}
