/**
 * @file rules_test.c
 * @brief Tests for the game rules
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

// Tolerance for float comparisons.
#define EPS 0.001f

/**
 * @brief A circle overlaps a rectangle when close enough
 *
 * @param none
 * @return none
 */
static void test_circle_rect(void) {
  Rectangle box = {10, 10, 20, 10};
  assert(rules_circle_rect((Vector2){20, 15}, 2.0f, box));
  assert(!rules_circle_rect((Vector2){0, 0}, 2.0f, box));
  assert(rules_circle_rect((Vector2){8, 8}, 3.0f, box));
  assert(!rules_circle_rect((Vector2){8, 8}, 2.0f, box));
}

/**
 * @brief Two circles overlap when the distance is within the radii sum
 *
 * @param none
 * @return none
 */
static void test_circle_circle(void) {
  assert(rules_circle_circle((Vector2){0, 0}, 5, (Vector2){8, 0}, 5));
  assert(rules_circle_circle((Vector2){0, 0}, 4, (Vector2){8, 0}, 4));
  assert(!rules_circle_circle((Vector2){0, 0}, 3, (Vector2){8, 0}, 4));
}

/**
 * @brief Speed rises with the score and caps
 *
 * @param none
 * @return none
 */
static void test_speed(void) {
  assert(rules_enemy_speed(0) == 80.0f);
  assert(rules_enemy_speed(10) > rules_enemy_speed(0));
  assert(rules_enemy_speed(100000) == RULES_MAX_SPEED);
}

/**
 * @brief Spawn interval shrinks and floors
 *
 * @param none
 * @return none
 */
static void test_spawn(void) {
  assert(rules_spawn_every(0) > rules_spawn_every(20));
  assert(rules_spawn_every(100000) == RULES_MIN_SPAWN);
}

/**
 * @brief Score combines coins and time
 *
 * @param none
 * @return none
 */
static void test_score(void) {
  assert(rules_score(0, 0.0f) == 0);
  assert(rules_score(3, 2.5f) == 32);
}

int main(void) {
  test_circle_rect(), test_circle_circle();
  test_speed(), test_spawn(), test_score();
  return 0;
}
