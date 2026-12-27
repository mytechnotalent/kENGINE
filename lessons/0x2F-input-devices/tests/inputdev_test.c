/**
 * @file inputdev_test.c
 * @brief Tests for the device-independent input helpers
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

#include "inputdev.h"
#include <assert.h>
#include <math.h>

// Tolerance for float comparisons.
#define EPS 0.001f
// Deadzone used by most cases.
#define DEAD 0.25f

/**
 * @brief Inside the deadzone the stick reads zero
 *
 * @param none
 * @return none
 */
static void test_dead_inside(void) {
  assert(stick_deadzone(0.1f, 0.1f, DEAD).x == 0.0f);
  assert(stick_deadzone(DEAD, 0.0f, DEAD).x == 0.0f);
}

/**
 * @brief Full deflection stays full length
 *
 * @param none
 * @return none
 */
static void test_full(void) {
  Vector2 s = stick_deadzone(1.0f, 0.0f, DEAD);
  assert(fabsf(s.x - 1.0f) < EPS && fabsf(s.y) < EPS);
}

/**
 * @brief Just outside the deadzone the magnitude is rescaled from zero
 *
 * @param none
 * @return none
 */
static void test_rescale(void) {
  Vector2 s = stick_deadzone(0.5f, 0.0f, DEAD);
  assert(fabsf(s.x - (0.5f - DEAD) / (1.0f - DEAD)) < EPS);
}

/**
 * @brief Direction is preserved and magnitude is 1 at full tilt
 *
 * @param none
 * @return none
 */
static void test_direction(void) {
  Vector2 s = stick_deadzone(0.6f, 0.8f, DEAD);
  assert(fabsf(s.x - 0.6f) < EPS && fabsf(s.y - 0.8f) < EPS);
  assert(fabsf(sqrtf(s.x * s.x + s.y * s.y) - 1.0f) < EPS);
}

/**
 * @brief Two keys held at once give a diagonal of length 1, not 1.41
 *
 * @param none
 * @return none
 */
static void test_diagonal(void) {
  Vector2 s = stick_deadzone(1.0f, 1.0f, DEAD);
  assert(fabsf(s.x - 0.7071f) < EPS && fabsf(s.y - 0.7071f) < EPS);
  s = stick_deadzone(-1.0f, 1.0f, 0.0f);
  assert(fabsf(s.x + 0.7071f) < EPS && fabsf(s.y - 0.7071f) < EPS);
}

/**
 * @brief An extreme deadzone is clamped instead of dividing by zero
 *
 * @param none
 * @return none
 */
static void test_dead_clamp(void) {
  Vector2 s = stick_deadzone(1.0f, 0.0f, 1.5f);
  assert(fabsf(s.x - 1.0f) < EPS);
}

/**
 * @brief Two key booleans become one axis
 *
 * @param none
 * @return none
 */
static void test_axis(void) {
  assert(axis_from(false, false) == 0.0f);
  assert(axis_from(true, false) == 1.0f);
  assert(axis_from(false, true) == -1.0f);
  assert(axis_from(true, true) == 0.0f);
}

/**
 * @brief Any-down scans the array
 *
 * @param none
 * @return none
 */
static void test_any(void) {
  const bool keys[3] = {false, true, false};
  assert(any_down(keys, 3));
  assert(!any_down(keys, 1));
}

/**
 * @brief Press and release edges fire once
 *
 * @param none
 * @return none
 */
static void test_edges(void) {
  button_t b = {0};
  assert(!button_pressed(&b, false));
  assert(button_pressed(&b, true));
  assert(!button_pressed(&b, true));
  assert(button_pressed(&b, false) == false && button_released(&b));
}

int main(void) {
  test_dead_inside(), test_full(), test_rescale();
  test_direction(), test_diagonal(), test_dead_clamp();
  test_axis(), test_any(), test_edges();
  return 0;
}
