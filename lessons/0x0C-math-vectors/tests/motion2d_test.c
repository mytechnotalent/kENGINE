/**
 * @file motion2d_test.c
 * @brief Tests for 2D vector motion helpers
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

#include "motion2d.h"
#include <assert.h>
#include <math.h>

// Tolerance for float comparisons.
#define EPS 0.0001f

/**
 * @brief A 3-4-5 triangle splits into a unit direction and length 5
 *
 * @param none
 * @return none
 */
static void test_split(void) {
  motion_t m = motion_split((Vector2){3.0f, 4.0f});
  assert(fabsf(m.length - 5.0f) < EPS);
  assert(fabsf(m.dir.x - 0.6f) < EPS);
  assert(fabsf(m.dir.y - 0.8f) < EPS);
}

/**
 * @brief A zero vector has no direction and no length
 *
 * @param none
 * @return none
 */
static void test_split_zero(void) {
  motion_t m = motion_split((Vector2){0.0f, 0.0f});
  assert(m.length == 0.0f);
  assert(m.dir.x == 0.0f && m.dir.y == 0.0f);
}

/**
 * @brief Seeking moves by the step in the right direction
 *
 * @param none
 * @return none
 */
static void test_seek(void) {
  Vector2 p = motion_seek((Vector2){0.0f, 0.0f}, (Vector2){10.0f, 0.0f}, 3.0f);
  assert(fabsf(p.x - 3.0f) < EPS);
  assert(fabsf(p.y) < EPS);
}

/**
 * @brief Seeking never passes the target
 *
 * @param none
 * @return none
 */
static void test_seek_reach(void) {
  Vector2 p = motion_seek((Vector2){0.0f, 0.0f}, (Vector2){2.0f, 0.0f}, 5.0f);
  assert(fabsf(p.x - 2.0f) < EPS);
}

/**
 * @brief Seeking from the target to itself stays finite
 *
 * @param none
 * @return none
 */
static void test_seek_same(void) {
  Vector2 p = motion_seek((Vector2){5.0f, 5.0f}, (Vector2){5.0f, 5.0f}, 3.0f);
  assert(p.x == 5.0f && p.y == 5.0f);
}

/**
 * @brief The dot product measures alignment
 *
 * @param none
 * @return none
 */
static void test_dot(void) {
  assert(motion_dot((Vector2){1.0f, 0.0f}, (Vector2){0.0f, 1.0f}) == 0.0f);
  assert(motion_dot((Vector2){2.0f, 3.0f}, (Vector2){4.0f, -1.0f}) == 5.0f);
  assert(motion_dot((Vector2){1.0f, 0.0f}, (Vector2){5.0f, 0.0f}) == 5.0f);
}

/**
 * @brief The cone accepts what is in front and inside the angle
 *
 * @param none
 * @return none
 */
static void test_cone_inside(void) {
  assert(motion_in_cone((Vector2){1.0f, 0.0f}, (Vector2){1.0f, 0.0f}, 0.866f));
  assert(!motion_in_cone((Vector2){1.0f, 0.0f}, (Vector2){0.0f, 1.0f}, 0.866f));
}

/**
 * @brief The cone rejects behind and degenerate inputs
 *
 * @param none
 * @return none
 */
static void test_cone_edges(void) {
  assert(
      !motion_in_cone((Vector2){1.0f, 0.0f}, (Vector2){-1.0f, 0.0f}, 0.866f));
  assert(!motion_in_cone((Vector2){0.0f, 0.0f}, (Vector2){1.0f, 0.0f}, 0.866f));
  assert(!motion_in_cone((Vector2){1.0f, 0.0f}, (Vector2){0.0f, 0.0f}, 0.866f));
}

int main(void) {
  test_split(), test_split_zero(), test_seek(), test_seek_reach();
  test_seek_same(), test_dot(), test_cone_inside(), test_cone_edges();
  return 0;
}
