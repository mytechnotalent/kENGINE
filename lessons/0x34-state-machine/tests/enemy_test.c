/**
 * @file enemy_test.c
 * @brief Headless tests for the enemy built on the state machine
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

// Enemy under test, standing at the origin.
static ai_ctx_t ctx;
// Its machine.
static fsm_t fsm;

/**
 * @brief Start a healthy idle enemy with sight 220 and range 60
 *
 * @param none
 * @return none
 */
static void setup(void) {
  ctx = (ai_ctx_t){{500, 0}, {0, 0}, 220.0f, 60.0f, 10, 0.0f};
  enemy_build(&fsm, &ctx);
}

/**
 * @brief Put the player at a distance and let the enemy look once
 *
 * @param d distance in pixels
 * @return state afterwards
 */
static int look(float d) {
  ctx.player = (Vector2){ctx.enemy.x + d, ctx.enemy.y};
  enemy_sense(&fsm, &ctx);
  return fsm_state(&fsm);
}

/**
 * @brief Walking closer goes from idle to chase to attack
 *
 * @param none
 * @return none
 */
static void test_approach(void) {
  setup();
  assert(look(300.0f) == AI_IDLE);
  assert(look(200.0f) == AI_CHASE);
  assert(look(50.0f) == AI_ATTACK);
}

/**
 * @brief Backing away goes from attack to chase to idle
 *
 * @param none
 * @return none
 */
static void test_back_away(void) {
  setup();
  look(50.0f);
  assert(fsm_state(&fsm) == AI_ATTACK);
  assert(look(61.0f) == AI_CHASE);
  assert(look(219.0f) == AI_CHASE);
  assert(look(221.0f) == AI_IDLE);
}

/**
 * @brief A chasing enemy moves, an attacking one stands still
 *
 * @param none
 * @return none
 */
static void test_act(void) {
  setup();
  look(50.0f), enemy_act(&fsm, &ctx, 0.1f);
  assert(ctx.enemy.x == 0.0f && ctx.flash == 0.1f);
  look(100.0f), enemy_act(&fsm, &ctx, 0.1f);
  assert(ctx.enemy.x > 13.9f && ctx.enemy.x < 14.1f && ctx.flash == 0.0f);
}

/**
 * @brief Zero health means dead, whatever the distance
 *
 * @param none
 * @return none
 */
static void test_die(void) {
  setup();
  look(50.0f), ctx.hp = 0;
  assert(look(50.0f) == AI_DEAD);
  assert(look(300.0f) == AI_DEAD);
}

int main(void) {
  test_approach(), test_back_away();
  test_act(), test_die();
  return 0;
}
