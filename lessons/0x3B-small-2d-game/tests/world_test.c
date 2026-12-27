/**
 * @file world_test.c
 * @brief Headless tests for the survival world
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

#include "world.h"
#include <assert.h>
#include <math.h>

// World under test.
static world_t w;

/**
 * @brief Start a run with all coins far from the player
 *
 * @param none
 * @return none
 */
static void setup(void) {
  world_reset(&w);
  for (int i = 0; i < COINS; ++i)
    w.coins[i] = (Vector2){30, 30};
}

/**
 * @brief Walking diagonally is not faster than walking straight
 *
 * @param none
 * @return none
 */
static void test_diagonal(void) {
  setup();
  Vector2 old = w.player;
  world_step(&w, (Vector2){1, 1}, 0.1f);
  float moved = hypotf(w.player.x - old.x, w.player.y - old.y);
  assert(fabsf(moved - PLAYER_SPEED * 0.1f) < 0.01f);
}

/**
 * @brief Enemies never appear near the player
 *
 * @param none
 * @return none
 */
static void test_safe_spawn(void) {
  setup();
  for (int i = 0; i < 20000; ++i) {
    Vector2 p = world_spawn_spot(&w);
    assert(hypotf(p.x - w.player.x, p.y - w.player.y) >= SAFE_DISTANCE);
  }
}

/**
 * @brief Place enemies diagonally off the player's corner and step once
 *
 * @param offset pixels from the player center on both axes
 * @param count enemies to place
 * @return events reported
 */
static int hits_at(float offset, int count) {
  setup();
  for (int i = 0; i < count; ++i)
    w.enemies[i] = (Vector2){w.player.x + offset, w.player.y + offset};
  w.enemy_count = count;
  world_step(&w, (Vector2){0, 0}, 0.0f);
  return eventq_count(&w.events);
}

/**
 * @brief The hit follows the drawn square, corners included, once per step
 *
 * @param none
 * @return none
 */
static void test_hit(void) {
  assert(hits_at(18.0f, 1) == 1);
  assert(eventq_peek(&w.events)->type == EV_HIT);
  assert(hits_at(20.0f, 1) == 0);
  assert(hits_at(18.0f, 3) == 1);
}

/**
 * @brief A collected coin is counted, reported and moved
 *
 * @param none
 * @return none
 */
static void test_coin(void) {
  setup();
  w.coins[3] = w.player;
  world_step(&w, (Vector2){0, 0}, 0.0f);
  assert(w.coin_count == 1 && eventq_count(&w.events) == 1);
  assert(eventq_peek(&w.events)->type == EV_COIN);
  assert(eventq_peek(&w.events)->x == w.player.x);
}

/**
 * @brief The first enemy appears after 1.2 seconds, and never more than fit
 *
 * @param none
 * @return none
 */
static void test_spawner(void) {
  setup(), world_step(&w, (Vector2){0, 0}, 1.1f);
  assert(w.enemy_count == 0);
  world_step(&w, (Vector2){0, 0}, 0.2f);
  assert(w.enemy_count == 1);
  w.enemy_count = ENEMIES, world_step(&w, (Vector2){0, 0}, 2.0f);
  assert(w.enemy_count == ENEMIES);
}

int main(void) {
  test_diagonal(), test_safe_spawn(), test_hit();
  test_coin(), test_spawner();
  return 0;
}
