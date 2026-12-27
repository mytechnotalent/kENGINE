/**
 * @file enemy_test.c
 * @brief Headless tests for the guard behavior tree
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

#include "enemy.h"
#include <assert.h>
#include <math.h>
#include <string.h>

// Frame time used by every case: 60 frames per second.
#define DT (1.0f / 60.0f)

// Guard under test.
static ai_ctx_t ctx;

/**
 * @brief Place a guard at the origin with home far to the right
 *
 * @param none
 * @return none
 */
static void setup(void) {
  ctx = (ai_ctx_t){.home = {600, 0}, .sight = 240, .range = 70, .dt = DT};
}

/**
 * @brief Put the player at a distance and tick once
 *
 * @param d distance in pixels
 * @return name of the action taken
 */
static const char *tick(float d) {
  ctx.player = (Vector2){ctx.enemy.x + d, ctx.enemy.y};
  bt_tick(enemy_tree(), &ctx);
  return ctx.action;
}

/**
 * @brief Distance between two points
 *
 * @param a first point
 * @param b second point
 * @return pixels
 */
static float apart(Vector2 a, Vector2 b) {
  return hypotf(a.x - b.x, a.y - b.y);
}

/**
 * @brief Distance picks attack, chase or wander
 *
 * @param none
 * @return none
 */
static void test_priority(void) {
  setup();
  assert(strcmp(tick(50.0f), "attack") == 0);
  assert(strcmp(tick(100.0f), "chase") == 0);
  assert(strcmp(tick(500.0f), "wander") == 0);
}

/**
 * @brief Tick once with the player far away and measure the step
 *
 * @param none
 * @return pixels the guard moved
 */
static float step_size(void) {
  Vector2 old = ctx.enemy;
  tick(1000.0f);
  return apart(ctx.enemy, old);
}

/**
 * @brief Losing the player makes the guard walk home, not jump there
 *
 * @param none
 * @return none
 */
static void test_no_jump(void) {
  setup();
  for (int i = 0; i < 900; ++i)
    assert(step_size() < 1.6f);
  assert(apart(ctx.enemy, ctx.home) < 61.0f);
}

int main(void) {
  test_priority(), test_no_jump();
  return 0;
}
