/**
 * @file level_test.c
 * @brief Tests for the milestone level queries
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

#include "level.h"
#include <assert.h>
#include <math.h>

// Tolerance for float comparisons.
#define EPS 0.01f

/**
 * @brief Walk many small steps in one direction
 *
 * @param p player
 * @param x step along x
 * @param y step along y
 * @param n number of steps
 * @return none
 */
static void go(player_t *p, float x, float y, int n) {
  for (int i = 0; i < n; ++i)
    level_walk(p, (Vector2){x, y});
}

/**
 * @brief The player starts on the floor of the open room
 *
 * @param none
 * @return none
 */
static void test_spawn(void) {
  player_t p = level_spawn();
  assert(level_sector(p.pos) == 1 && p.feet == 0.0f);
  assert(fabsf(level_eye(&p).y - 1.6f) < EPS);
  assert(level_sector((Vector2){-1, -1}) == 0);
  assert(level_map()->width == 10 && level_map()->height == 8);
}

/**
 * @brief Walls stop the body 0.3 units before the eye reaches them
 *
 * @param none
 * @return none
 */
static void test_walls(void) {
  player_t p = level_spawn();
  go(&p, 0.05f, 0.0f, 400);
  assert(p.pos.x > 8.6f && p.pos.x <= 8.7f);
  go(&p, 0.0f, 0.05f, 400);
  assert(p.pos.y > 6.6f && p.pos.y <= 6.7f);
}

/**
 * @brief Moving into a wall at an angle slides along it
 *
 * @param none
 * @return none
 */
static void test_slide(void) {
  player_t p = level_spawn();
  go(&p, -0.05f, 0.05f, 40);
  assert(p.pos.x >= 1.3f && fabsf(p.pos.y - 3.5f) < EPS);
}

/**
 * @brief The ledge is reached over the platform
 *
 * @param none
 * @return none
 */
static void test_ledge(void) {
  player_t p = {{1.5f, 3.0f}, 0.0f};
  go(&p, 0.05f, 0.0f, 20);
  assert(p.feet == 1.0f);
  go(&p, 0.05f, 0.0f, 20);
  assert(fabsf(p.feet - 1.6f) < EPS);
}

/**
 * @brief From the room the ledge is a wall
 *
 * @param none
 * @return none
 */
static void test_ledge_wall(void) {
  player_t p = {{4.5f, 3.0f}, 0.0f};
  go(&p, -0.05f, 0.0f, 40);
  assert(p.feet == 0.0f && p.pos.x >= 4.3f);
}

/**
 * @brief The eyes go down under the low ceiling and up again behind it
 *
 * @param none
 * @return none
 */
static void test_duck(void) {
  player_t p = {{5.5f, 3.0f}, 0.0f};
  go(&p, 0.05f, 0.0f, 20);
  assert(level_sector(p.pos) == 3 && fabsf(level_eye(&p).y - 1.2f) < EPS);
  go(&p, 0.05f, 0.0f, 40);
  assert(level_sector(p.pos) == 1 && fabsf(level_eye(&p).y - 1.6f) < EPS);
}

/**
 * @brief Lamps light their surroundings and leave the rest dim
 *
 * @param none
 * @return none
 */
static void test_light(void) {
  assert(level_light((Vector3){2.5f, 2.5f, 5.5f}) == 255);
  assert(level_light((Vector3){2.5f, 0.5f, 5.5f}) == 165);
  assert(level_light((Vector3){6.5f, 0.0f, 6.9f}) == LEVEL_DIM);
}

/**
 * @brief Rays stop at the wall and at the floor
 *
 * @param none
 * @return none
 */
static void test_wall(void) {
  ray_t east = {{1.5f, 0.5f, 5.5f}, {1, 0, 0}};
  ray_t down = {{1.5f, 1.6f, 5.5f}, {0, -1, 0}};
  assert(fabsf(level_wall(east) - 7.5f) < EPS);
  assert(fabsf(level_wall(down) - 1.6f) < EPS);
}

/**
 * @brief A sprite is a target only when nothing solid is in front
 *
 * @param none
 * @return none
 */
static void test_target(void) {
  const Vector3 at[] = {{5.5f, 0.5f, 3.0f}, {5.5f, 0.5f, 5.5f}};
  const float radii[] = {0.45f, 0.45f};
  ray_t open = {{1.5f, 0.5f, 5.5f}, {1, 0, 0}};
  ray_t hidden = {{1.5f, 0.5f, 3.0f}, {1, 0, 0}};
  assert(level_target(open, at, radii, 2) == 1);
  assert(level_target(hidden, at, radii, 2) == -1);
}

int main(void) {
  level_init();
  test_spawn(), test_walls(), test_slide();
  test_ledge(), test_ledge_wall(), test_duck();
  test_light(), test_wall(), test_target();
  return 0;
}
