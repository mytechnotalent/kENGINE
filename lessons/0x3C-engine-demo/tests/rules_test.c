/**
 * @file rules_test.c
 * @brief Tests for the Pong rules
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

#include "rules.h"
#include <assert.h>
#include <math.h>

// Tolerance for float comparisons.
#define EPS 0.001f

/**
 * @brief A ball overlaps a paddle only when close enough
 *
 * @param none
 * @return none
 */
static void test_hits(void) {
  Rectangle pad = {10, 100, 12, 80};
  assert(ball_hits((Vector2){16, 140}, pad));
  assert(!ball_hits((Vector2){100, 140}, pad));
  assert(ball_hits((Vector2){22 + BALL_R - 1, 100}, pad));
}

/**
 * @brief The bounce factor runs from top to bottom and clamps
 *
 * @param none
 * @return none
 */
static void test_bounce(void) {
  Rectangle pad = {0, 100, 10, 80};
  assert(fabsf(paddle_bounce((Vector2){0, 140}, pad)) < EPS);
  assert(paddle_bounce((Vector2){0, 90}, pad) == -1.0f);
  assert(paddle_bounce((Vector2){0, 200}, pad) == 1.0f);
}

/**
 * @brief Walls flip velocity only when crossed while heading outward
 *
 * @param none
 * @return none
 */
static void test_wall(void) {
  assert(wall_bounce((Vector2){5, 0}, (Vector2){0, -5}, 100).y == 5);
  assert(wall_bounce((Vector2){5, 100}, (Vector2){0, 5}, 100).y == -5);
  assert(wall_bounce((Vector2){5, 50}, (Vector2){0, 5}, 100).y == 5);
  assert(wall_bounce((Vector2){5, 0}, (Vector2){0, 5}, 100).y == 5);
}

/**
 * @brief Points go to the side the ball left through
 *
 * @param none
 * @return none
 */
static void test_points(void) {
  assert(point_scored((Vector2){400, 200}, 800) == 0);
  assert(point_scored((Vector2){-BALL_R - 1, 200}, 800) == 2);
  assert(point_scored((Vector2){800 + BALL_R + 1, 200}, 800) == 1);
}

int main(void) {
  test_hits(), test_bounce();
  test_wall(), test_points();
  return 0;
}
