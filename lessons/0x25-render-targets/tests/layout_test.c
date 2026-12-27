/**
 * @file layout_test.c
 * @brief Tests for fitting rectangles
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

#include "layout.h"
#include <assert.h>
#include <math.h>

// Tolerance for float comparisons.
#define EPS 0.001f

/**
 * @brief A matching aspect ratio fills the window
 *
 * @param none
 * @return none
 */
static void test_exact(void) {
  Rectangle r = layout_fit(320, 180, 800, 450);
  assert(fabsf(r.width - 800.0f) < EPS && fabsf(r.height - 450.0f) < EPS);
  assert(r.x == 0.0f && r.y == 0.0f);
}

/**
 * @brief A taller source is letterboxed left and right
 *
 * @param none
 * @return none
 */
static void test_pillarbox(void) {
  Rectangle r = layout_fit(320, 240, 800, 450);
  assert(fabsf(r.width - 600.0f) < EPS && fabsf(r.height - 450.0f) < EPS);
  assert(fabsf(r.x - 100.0f) < EPS && r.y == 0.0f);
}

/**
 * @brief A wider source is letterboxed top and bottom
 *
 * @param none
 * @return none
 */
static void test_letterbox(void) {
  Rectangle r = layout_fit(400, 100, 200, 200);
  assert(fabsf(r.width - 200.0f) < EPS && fabsf(r.height - 50.0f) < EPS);
  assert(r.x == 0.0f && fabsf(r.y - 75.0f) < EPS);
}

/**
 * @brief Empty or negative sizes give an empty rectangle
 *
 * @param none
 * @return none
 */
static void test_empty(void) {
  Rectangle r = layout_fit(0, 10, 100, 100);
  assert(r.width == 0.0f && r.height == 0.0f);
}

/**
 * @brief Integer scaling rounds down to whole multiples
 *
 * @param none
 * @return none
 */
static void test_integer(void) {
  Rectangle r = layout_integer(320, 180, 800, 450);
  assert(fabsf(r.width - 640.0f) < EPS && fabsf(r.height - 360.0f) < EPS);
  assert(fabsf(r.x - 80.0f) < EPS && fabsf(r.y - 45.0f) < EPS);
}

/**
 * @brief A source larger than the window fits at scale zero
 *
 * @param none
 * @return none
 */
static void test_integer_small(void) {
  Rectangle r = layout_integer(800, 450, 320, 180);
  assert(r.width == 0.0f && r.height == 0.0f);
}

/**
 * @brief Integer scaling of an empty size is empty, not NaN
 *
 * @param none
 * @return none
 */
static void test_integer_empty(void) {
  Rectangle r = layout_integer(0, 240, 800, 450);
  assert(r.width == 0.0f && r.height == 0.0f);
  assert(r.x == 400.0f && r.y == 225.0f);
  r = layout_integer(320, 0, 800, 450);
  assert(r.width == 0.0f && r.height == 0.0f);
}

int main(void) {
  test_exact(), test_pillarbox();
  test_letterbox(), test_empty();
  test_integer(), test_integer_small(), test_integer_empty();
  return 0;
}
