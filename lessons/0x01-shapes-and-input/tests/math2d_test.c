/**
 * @file math2d_test.c
 * @brief Tests for the 2D geometry helpers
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

#include "math2d.h"
#include <assert.h>

// Area used by every case.
static const Rectangle AREA = {0.0f, 0.0f, 800.0f, 450.0f};
// Square side used by every case.
static const float SIZE = 32.0f;

/**
 * @brief A point inside stays where it is
 *
 * @param none
 * @return none
 */
static void test_inside(void) {
  Vector2 p = math2d_clamp((Vector2){400.0f, 225.0f}, SIZE, AREA);
  assert(p.x == 400.0f && p.y == 225.0f);
}

/**
 * @brief A point above and left is pushed to the corner
 *
 * @param none
 * @return none
 */
static void test_top_left(void) {
  Vector2 p = math2d_clamp((Vector2){-100.0f, -100.0f}, SIZE, AREA);
  assert(p.x == 16.0f && p.y == 16.0f);
}

/**
 * @brief A point below and right is pushed to the corner
 *
 * @param none
 * @return none
 */
static void test_bottom_right(void) {
  Vector2 p = math2d_clamp((Vector2){10000.0f, 10000.0f}, SIZE, AREA);
  assert(p.x == 784.0f && p.y == 434.0f);
}

/**
 * @brief Exactly on the edge is still legal
 *
 * @param none
 * @return none
 */
static void test_edge(void) {
  Vector2 p = math2d_clamp((Vector2){16.0f, 434.0f}, SIZE, AREA);
  assert(p.x == 16.0f && p.y == 434.0f);
}

int main(void) {
  test_inside();
  test_top_left();
  test_bottom_right();
  test_edge();
  return 0;
}
