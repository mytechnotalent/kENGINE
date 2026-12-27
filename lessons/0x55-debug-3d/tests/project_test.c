/**
 * @file project_test.c
 * @brief Tests for world-to-screen projection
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
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER
 * DEALINGS IN THE SOFTWARE.
 */

#include "project.h"
#include <assert.h>
#include <math.h>

// Screen and tolerance used by every case.
static const Vector2 SIZE = {800, 450};
#define EPS 0.5f

/**
 * @brief A point straight ahead lands in the center
 *
 * @param none
 * @return none
 */
static void test_center(void) {
  projected_t p = project_point((Vector3){0, 0, -5}, (Vector3){0},
                                (Vector3){0, 0, -1}, 60.0f, SIZE);
  assert(p.front);
  assert(fabsf(p.screen.x - 400.0f) < EPS && fabsf(p.screen.y - 225.0f) < EPS);
}

/**
 * @brief Right and up map to the expected screen directions
 *
 * @param none
 * @return none
 */
static void test_axes(void) {
  projected_t r = project_point((Vector3){5, 0, -5}, (Vector3){0},
                                (Vector3){0, 0, -1}, 60.0f, SIZE);
  projected_t u = project_point((Vector3){0, 5, -5}, (Vector3){0},
                                (Vector3){0, 0, -1}, 60.0f, SIZE);
  assert(r.screen.x > 400.0f && fabsf(r.screen.y - 225.0f) < EPS);
  assert(u.screen.y < 225.0f && fabsf(u.screen.x - 400.0f) < EPS);
}

/**
 * @brief Points behind the eye are marked
 *
 * @param none
 * @return none
 */
static void test_behind(void) {
  projected_t p = project_point((Vector3){0, 0, 5}, (Vector3){0},
                                (Vector3){0, 0, -1}, 60.0f, SIZE);
  assert(!p.front);
}

/**
 * @brief Perspective shrinks offsets with distance
 *
 * @param none
 * @return none
 */
static void test_perspective(void) {
  projected_t near = project_point((Vector3){1, 0, -2}, (Vector3){0},
                                   (Vector3){0, 0, -1}, 60.0f, SIZE);
  projected_t far = project_point((Vector3){1, 0, -8}, (Vector3){0},
                                  (Vector3){0, 0, -1}, 60.0f, SIZE);
  assert(near.screen.x - 400.0f > far.screen.x - 400.0f);
}

/**
 * @brief Twice the offset at twice the distance maps to the same pixel
 *
 * @param none
 * @return none
 */
static void test_similar(void) {
  projected_t a = project_point((Vector3){1, 0, -4}, (Vector3){0},
                                (Vector3){0, 0, -1}, 60.0f, SIZE);
  projected_t b = project_point((Vector3){2, 0, -8}, (Vector3){0},
                                (Vector3){0, 0, -1}, 60.0f, SIZE);
  assert(fabsf(a.screen.x - b.screen.x) < EPS);
}

int main(void) {
  test_center(), test_axes();
  test_behind(), test_perspective(), test_similar();
  return 0;
}
