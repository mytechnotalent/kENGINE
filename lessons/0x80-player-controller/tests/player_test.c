/**
 * @file player_test.c
 * @brief Tests for the player controller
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

#include "player.h"
#include "raymath.h"
#include <assert.h>
#include <math.h>

// Tolerance for float comparisons.
#define EPS 0.001f

// Walls at x = 0 and x = 5, floor 0.
static const char *const WALL[] = {"######", "#0000#", "#0000#", "######"};
static const heightmap_t WALLMAP = {6, 4, WALL};
// A half-unit step at x = 3 and a full-unit step at x = 6.
static const char *const STEPS[] = {"########", "#001002#", "########"};
static const heightmap_t STEPMAP = {8, 3, STEPS};

/**
 * @brief A player starts at height zero, not grounded yet
 *
 * @param none
 * @return none
 */
static void test_init(void) {
  player_t p;
  player_init(&p, (Vector2){1.5f, 1.5f});
  assert(p.z == 0.0f && !p.grounded);
}

/**
 * @brief Walking into a wall stops
 *
 * @param none
 * @return none
 */
static void test_wall(void) {
  player_t p;
  cmd_t c = {{1, 0}, 0, false};
  player_init(&p, (Vector2){3.5f, 1.5f});
  for (int i = 0; i < 20; ++i)
    player_update(&p, &c, &WALLMAP, 0.05f);
  assert(p.pos.x < 5.0f);
}

/**
 * @brief A half-unit step is climbed, a full-unit one is not
 *
 * @param none
 * @return none
 */
/**
 * @brief Walk a player right for some frames on the step map
 *
 * @param p player
 * @param frames frames to run
 * @return none
 */
static void walk(player_t *p, int frames) {
  cmd_t c = {{1, 0}, 0, false};
  for (int i = 0; i < frames; ++i)
    player_update(p, &c, &STEPMAP, 0.02f);
}

/**
 * @brief A half-unit step is climbed
 *
 * @param none
 * @return none
 */
static void test_steps(void) {
  player_t p;
  player_init(&p, (Vector2){2.5f, 1.5f});
  walk(&p, 10);
  assert(p.pos.x > 3.0f && fabsf(p.z - UNIT) < EPS);
}

/**
 * @brief A full-unit step is not
 *
 * @param none
 * @return none
 */
static void test_steps_blocked(void) {
  player_t p;
  player_init(&p, (Vector2){2.5f, 1.5f});
  walk(&p, 50);
  assert(p.pos.x < 6.0f);
}

/**
 * @brief A player standing on the wall map after one frame
 *
 * @param none
 * @return player
 */
static player_t grounded(void) {
  player_t p;
  cmd_t idle = {{0, 0}, 0, false};
  player_init(&p, (Vector2){1.5f, 1.5f});
  player_update(&p, &idle, &WALLMAP, 0.02f);
  return p;
}

/**
 * @brief Jumping leaves the ground
 *
 * @param none
 * @return none
 */
static void test_jump(void) {
  player_t p = grounded();
  cmd_t jump = {{0, 0}, 0, true};
  assert(p.grounded);
  player_update(&p, &jump, &WALLMAP, 0.02f);
  assert(!p.grounded && p.vz > 0.0f);
}

/**
 * @brief Run the player until it has landed again
 *
 * @param p player
 * @return none
 */
static void settle(player_t *p) {
  cmd_t idle = {{0, 0}, 0, false};
  for (int i = 0; i < 100; ++i)
    player_update(p, &idle, &WALLMAP, 0.02f);
}

/**
 * @brief Jumping lands again
 *
 * @param none
 * @return none
 */
static void test_jump_lands(void) {
  player_t p = grounded();
  cmd_t jump = {{0, 0}, 0, true};
  player_update(&p, &jump, &WALLMAP, 0.02f);
  settle(&p);
  assert(p.grounded && fabsf(p.z) < EPS);
}

/**
 * @brief Looking accumulates
 *
 * @param none
 * @return none
 */
static void test_look(void) {
  player_t p;
  cmd_t look = {{0, 0}, 0.5f, false};
  player_init(&p, (Vector2){1.5f, 1.5f});
  player_update(&p, &look, &WALLMAP, 0.02f);
  assert(fabsf(p.yaw - 0.5f) < EPS);
}

/**
 * @brief No input moves nothing
 *
 * @param none
 * @return none
 */
static void test_idle(void) {
  player_t p;
  cmd_t idle = {{0, 0}, 0, false};
  player_init(&p, (Vector2){1.5f, 1.5f});
  Vector2 before = p.pos;
  player_update(&p, &idle, &WALLMAP, 0.02f);
  assert(Vector2Equals(before, p.pos));
}

/**
 * @brief A player that has walked two steps past the edge of the half step
 *
 * @param none
 * @return player
 */
static player_t on_ledge(void) {
  player_t p;
  player_init(&p, (Vector2){3.9f, 1.5f});
  walk(&p, 2);
  return p;
}

/**
 * @brief Walking off a ledge is falling, and falling cannot jump
 *
 * @param none
 * @return none
 */
static void test_ledge(void) {
  player_t p = on_ledge();
  cmd_t jump = {{0, 0}, 0, true};
  assert(p.pos.x > 4.0f && p.z > 0.0f && !p.grounded);
  player_update(&p, &jump, &STEPMAP, 0.02f);
  assert(p.vz < 0.0f);
}

int main(void) {
  test_init(), test_wall();
  test_steps(), test_steps_blocked();
  test_jump(), test_jump_lands();
  test_look(), test_idle();
  test_ledge();
  return 0;
}
