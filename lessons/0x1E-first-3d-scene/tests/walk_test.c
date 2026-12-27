/**
 * @file walk_test.c
 * @brief Tests for the walking direction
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

#include "walk.h"
#include "raymath.h"
#include <assert.h>
#include <math.h>

// Tolerance for float comparisons.
#define EPS 0.001f

/**
 * @brief Yaw 0 walks toward -z and strafes toward +x
 *
 * @param none
 * @return none
 */
static void test_axes(void) {
  cam_t c = {{0, 0, 0}, 0.0f, 0.0f};
  Vector2 f = walk_delta(&c, 1, 0, 2.0f), s = walk_delta(&c, 0, 1, 2.0f);
  assert(fabsf(f.x) < EPS && fabsf(f.y + 2.0f) < EPS);
  assert(fabsf(s.x - 2.0f) < EPS && fabsf(s.y) < EPS);
}

/**
 * @brief A diagonal step is as long as a straight one
 *
 * @param none
 * @return none
 */
static void test_diagonal(void) {
  cam_t c = {{0, 0, 0}, 0.7f, 0.0f};
  assert(fabsf(Vector2Length(walk_delta(&c, 1, 0, 0.5f)) - 0.5f) < EPS);
  assert(fabsf(Vector2Length(walk_delta(&c, 1, 1, 0.5f)) - 0.5f) < EPS);
  assert(fabsf(Vector2Length(walk_delta(&c, -1, 1, 0.5f)) - 0.5f) < EPS);
}

/**
 * @brief Looking up or down does not change the step
 *
 * @param none
 * @return none
 */
static void test_pitch(void) {
  cam_t level = {{0, 0, 0}, 0.7f, 0.0f}, up = {{0, 0, 0}, 0.7f, 1.5f};
  Vector2 a = walk_delta(&level, 1, 1, 0.5f), b = walk_delta(&up, 1, 1, 0.5f);
  assert(Vector2Distance(a, b) < EPS);
}

/**
 * @brief No keys, no movement
 *
 * @param none
 * @return none
 */
static void test_still(void) {
  cam_t c = {{0, 0, 0}, 0.7f, 0.2f};
  assert(Vector2Length(walk_delta(&c, 0, 0, 0.5f)) == 0.0f);
}

/**
 * @brief Run every test
 *
 * @param none
 * @return 0 on success
 */
int main(void) {
  test_axes(), test_diagonal();
  test_pitch(), test_still();
  return 0;
}
