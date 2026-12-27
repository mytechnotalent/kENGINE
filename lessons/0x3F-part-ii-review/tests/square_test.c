/**
 * @file square_test.c
 * @brief Headless tests for the transformed square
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

#include "square.h"
#include <assert.h>
#include <math.h>
#include <stdbool.h>

/**
 * @brief Whether a point is where it should be
 *
 * @param p point
 * @param x expected horizontal position
 * @param y expected vertical position
 * @return true within a hundredth of a pixel
 */
static bool at(Vector2 p, float x, float y) {
  return fabsf(p.x - x) < 0.01f && fabsf(p.y - y) < 0.01f;
}

/**
 * @brief The matrix of the panel: center, turn, make 1.5 times larger
 *
 * @param angle radians
 * @return matrix
 */
static mat3_t panel(float angle) {
  return mat3_mul(mat3_translate(400, 225),
                  mat3_mul(mat3_rotate(angle), mat3_scale(1.5f, 1.5f)));
}

/**
 * @brief Without a turn the square is scaled and moved
 *
 * @param none
 * @return none
 */
static void test_still(void) {
  Vector2 c[SQUARE_CORNERS];
  square_corners(panel(0.0f), 40.0f, c);
  assert(at(c[0], 340, 165) && at(c[1], 340, 285));
  assert(at(c[2], 460, 285) && at(c[3], 460, 165));
}

/**
 * @brief An eighth of a turn puts a corner straight above the center
 *
 * @param none
 * @return none
 */
static void test_turned(void) {
  Vector2 c[SQUARE_CORNERS];
  square_corners(panel(PI / 4.0f), 40.0f, c);
  assert(at(c[0], 400, 140.147f) && at(c[2], 400, 309.853f));
}

int main(void) {
  test_still(), test_turned();
  return 0;
}
