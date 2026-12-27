/**
 * @file rotation_test.c
 * @brief Tests for rotation frame selection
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

#include "rotation.h"
#include "raymath.h"
#include <assert.h>
#include <math.h>

// The actor sits at the origin in every case.
static const Vector2 AT = {0, 0};

/**
 * @brief Cardinal eye positions pick the expected frames
 *
 * @param none
 * @return none
 */
static void test_cardinals(void) {
  assert(rotation_frame((Vector2){0, 10}, AT, 8) == 0);
  assert(rotation_frame((Vector2){10, 0}, AT, 8) == 2);
  assert(rotation_frame((Vector2){0, -10}, AT, 8) == 4);
  assert(rotation_frame((Vector2){-10, 0}, AT, 8) == 6);
  assert(rotation_frame((Vector2){10, 0}, AT, 16) == 4);
}

/**
 * @brief Degenerate counts and positions are safe
 *
 * @param none
 * @return none
 */
static void test_degenerate(void) {
  assert(rotation_frame((Vector2){10, 0}, AT, 1) == 0);
  assert(rotation_frame(AT, AT, 8) == 0);
}

/**
 * @brief The mirrored half reuses stored frames
 *
 * @param none
 * @return none
 */
static void test_mirror(void) {
  assert(rotation_stored(0, 8) == 0 && !rotation_mirror(0, 8));
  assert(rotation_stored(4, 8) == 4 && !rotation_mirror(4, 8));
  assert(rotation_stored(5, 8) == 3 && rotation_mirror(5, 8));
  assert(rotation_stored(7, 8) == 1 && rotation_mirror(7, 8));
  assert(rotation_stored(0, 1) == 0);
}

/**
 * @brief Sheet rectangles come from row-major cells
 *
 * @param none
 * @return none
 */
static void test_rect(void) {
  Rectangle r = rotation_rect(2, 3, 32, 32);
  assert(r.x == 96 && r.y == 64 && r.width == 32 && r.height == 32);
}

/**
 * @brief Direction shown by the stored picture of a frame, after mirroring
 *
 * @param f rotation frame of 8
 * @return unit direction, y toward the viewer
 */
static Vector2 arrow(int f) {
  float a = (float)rotation_stored(f, 8) * PI / 4;
  return (Vector2){rotation_mirror(f, 8) ? -sinf(a) : sinf(a), cosf(a)};
}

/**
 * @brief A stored picture, flipped left to right, points where its frame should
 *
 * @param none
 * @return none
 */
static void test_mirror_direction(void) {
  for (int f = 0; f < 8; ++f) {
    float want = (float)f * PI / 4;
    Vector2 have = arrow(f);
    assert(fabsf(have.x - sinf(want)) < 0.001f);
    assert(fabsf(have.y - cosf(want)) < 0.001f);
  }
}

/**
 * @brief A mirrored source keeps the left edge of its own cell
 *
 * @param none
 * @return none
 */
static void test_source(void) {
  Rectangle a = rotation_source(3, 32, false), b = rotation_source(3, 32, true);
  assert(a.x == 96 && a.width == 32);
  assert(b.x == 96 && b.width == -32 && b.height == 32);
}

int main(void) {
  test_mirror_direction(), test_source();
  test_cardinals(), test_degenerate();
  test_mirror(), test_rect();
  return 0;
}
