/**
 * @file pickup_test.c
 * @brief Tests for world pickups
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

#include "pickup.h"
#include <assert.h>
#include <math.h>

// Tolerance for float comparisons.
#define EPS 0.001f
// Where every pickup in the tests lies.
#define SPOT ((Vector2){100, 100})

/**
 * A hurt player with no armor and no ammo.
 *
 * @param none
 * @return player
 */
static player_t hurt(void) {
  player_t pl;
  player_init(&pl, 50);
  health_damage(&pl.health, 40.0f);
  return pl;
}

/**
 * @brief A health pack heals a hurt player and vanishes
 *
 * @param none
 * @return none
 */
static void test_health(void) {
  player_t pl = hurt();
  pickup_t p = pickup_make(SPOT, PICK_HEALTH, 20.0f, 1.0f);
  assert(pickup_update(&p, &pl, SPOT, 0.0f));
  assert(fabsf(pl.health.hp - 80.0f) < EPS && !pickup_visible(&p));
}

/**
 * @brief A full player leaves the pack lying
 *
 * @param none
 * @return none
 */
static void test_full_leaves(void) {
  player_t pl;
  player_init(&pl, 50);
  pickup_t p = pickup_make(SPOT, PICK_HEALTH, 20.0f, 0.0f);
  assert(!pickup_update(&p, &pl, SPOT, 0.0f));
  assert(pickup_visible(&p) && pl.health.hp == HEALTH_MAX);
}

/**
 * @brief An armor pickup raises armor
 *
 * @param none
 * @return none
 */
static void test_armor(void) {
  player_t pl;
  pickup_t a = pickup_make(SPOT, PICK_ARMOR, 30.0f, 0.0f);
  player_init(&pl, 50);
  assert(pickup_update(&a, &pl, SPOT, 0.0f));
  assert(fabsf(pl.health.armor - 30.0f) < EPS);
}

/**
 * @brief An ammo pickup stops at the shell cap
 *
 * @param none
 * @return none
 */
static void test_ammo(void) {
  player_t pl;
  pickup_t m = pickup_make(SPOT, PICK_AMMO, 80.0f, 0.0f);
  player_init(&pl, 50);
  assert(pickup_update(&m, &pl, SPOT, 0.0f));
  assert(pl.ammo == 50);
}

/**
 * @brief Distance decides the touch, the radius counting as inside
 *
 * @param none
 * @return none
 */
static void test_touch(void) {
  player_t pl = hurt();
  pickup_t p = pickup_make(SPOT, PICK_AMMO, 5.0f, 0.0f);
  assert(!pickup_update(&p, &pl, (Vector2){150, 100}, 0.0f));
  assert(pickup_update(&p, &pl, (Vector2){100 + PICK_RADIUS, 100}, 0.0f));
}

/**
 * @brief A taken pickup does not collect twice
 *
 * @param none
 * @return none
 */
static void test_once(void) {
  player_t pl = hurt();
  pickup_t p = pickup_make(SPOT, PICK_HEALTH, 10.0f, 0.0f);
  assert(pickup_update(&p, &pl, SPOT, 0.0f));
  float hp = pl.health.hp;
  assert(!pickup_update(&p, &pl, SPOT, 0.0f));
  assert(pl.health.hp == hp);
}

/**
 * @brief A taken pickup stays gone before its timer
 *
 * @param none
 * @return none
 */
static void test_respawn(void) {
  player_t pl = hurt();
  pickup_t p = pickup_make(SPOT, PICK_HEALTH, 10.0f, 1.0f);
  assert(pickup_update(&p, &pl, SPOT, 0.0f));
  pickup_update(&p, &pl, (Vector2){0, 0}, 0.5f);
  assert(!pickup_visible(&p));
}

/**
 * @brief A respawning pickup returns after its timer
 *
 * @param none
 * @return none
 */
static void test_respawn_back(void) {
  player_t pl = hurt();
  pickup_t p = pickup_make(SPOT, PICK_HEALTH, 10.0f, 1.0f);
  pickup_update(&p, &pl, SPOT, 0.0f);
  pickup_update(&p, &pl, (Vector2){0, 0}, 1.1f);
  assert(pickup_visible(&p));
}

/**
 * @brief A one-shot pickup stays gone
 *
 * @param none
 * @return none
 */
static void test_one_shot(void) {
  player_t pl = hurt();
  pickup_t p = pickup_make(SPOT, PICK_AMMO, 5.0f, 0.0f);
  assert(pickup_update(&p, &pl, SPOT, 0.0f));
  for (int i = 0; i < 100; ++i)
    pickup_update(&p, &pl, SPOT, 0.1f);
  assert(!pickup_visible(&p));
}

int main(void) {
  test_health(), test_full_leaves();
  test_armor(), test_ammo(), test_touch();
  test_once(), test_respawn(), test_respawn_back(), test_one_shot();
  return 0;
}
