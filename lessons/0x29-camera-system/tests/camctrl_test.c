/**
 * @file camctrl_test.c
 * @brief Tests for the camera modes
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

#include "camctrl.h"
#include "raymath.h"
#include <assert.h>
#include <math.h>

// Tolerance for float comparisons.
#define EPS 0.001f

/**
 * @brief Orbit keeps a constant distance from the target
 *
 * @param none
 * @return none
 */
static void test_orbit_radius(void) {
  camctrl_t c;
  camctrl_init(&c);
  c.mode = CAM_ORBIT, c.dist = 5.0f;
  Vector3 p = camctrl_position(&c);
  assert(fabsf(Vector3Distance(p, c.target) - 5.0f) < EPS);
}

/**
 * @brief Raising pitch raises the eye
 *
 * @param none
 * @return none
 */
static void test_orbit_pitch(void) {
  camctrl_t c;
  camctrl_init(&c);
  c.yaw = 0.0f, c.pitch = 0.0f;
  Vector3 flat = camctrl_position(&c);
  c.pitch = 1.0f;
  assert(camctrl_position(&c).y > flat.y);
}

/**
 * @brief Follow sits at a fixed height
 *
 * @param none
 * @return none
 */
static void test_follow_height(void) {
  camctrl_t c;
  camctrl_init(&c);
  c.mode = CAM_FOLLOW, c.dist = 6.0f;
  Vector3 p = camctrl_position(&c);
  assert(fabsf(p.y - (c.target.y + CAMCTRL_HEIGHT)) < EPS);
}

/**
 * @brief Follow keeps its distance on the map plane
 *
 * @param none
 * @return none
 */
static void test_follow_distance(void) {
  camctrl_t c;
  camctrl_init(&c);
  c.mode = CAM_FOLLOW, c.dist = 6.0f;
  Vector3 p = camctrl_position(&c);
  Vector2 flat = {p.x - c.target.x, p.z - c.target.z};
  assert(fabsf(Vector2Length(flat) - 6.0f) < EPS);
}

/**
 * @brief Modes cycle
 *
 * @param none
 * @return none
 */
static void test_next(void) {
  camctrl_t c;
  camctrl_init(&c);
  assert(c.mode == CAM_ORBIT);
  camctrl_next(&c);
  assert(c.mode == CAM_FOLLOW);
}

/**
 * @brief Modes wrap back to the first
 *
 * @param none
 * @return none
 */
static void test_next_wraps(void) {
  camctrl_t c;
  camctrl_init(&c);
  camctrl_next(&c);
  camctrl_next(&c);
  assert(c.mode == CAM_ORBIT);
}

/**
 * @brief Zoom clamps at both ends
 *
 * @param none
 * @return none
 */
static void test_zoom(void) {
  camctrl_t c;
  camctrl_init(&c);
  camctrl_zoom(&c, 100.0f);
  assert(c.dist == CAMCTRL_MAX);
  camctrl_zoom(&c, -100.0f);
  assert(c.dist == CAMCTRL_MIN);
}

/**
 * @brief A zero time step changes nothing
 *
 * @param none
 * @return none
 */
static void test_smooth_zero(void) {
  Vector3 p =
      camctrl_smooth((Vector3){1, 2, 3}, (Vector3){9, 9, 9}, 5.0f, 0.0f);
  assert(Vector3Distance(p, (Vector3){1, 2, 3}) < EPS);
}

/**
 * @brief Repeated smoothing converges without overshooting
 *
 * @param none
 * @return none
 */
static void test_smooth_approach(void) {
  Vector3 p = {0, 0, 0};
  Vector3 goal = {10, 0, 0};
  for (int i = 0; i < 100; ++i)
    p = camctrl_smooth(p, goal, 5.0f, 0.016f);
  assert(fabsf(p.x - 10.0f) < 0.01f);
}

int main(void) {
  test_orbit_radius(), test_orbit_pitch();
  test_follow_height(), test_follow_distance();
  test_next(), test_next_wraps(), test_zoom();
  test_smooth_zero(), test_smooth_approach();
  return 0;
}
