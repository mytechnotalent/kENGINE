/**
 * @file enemy_test.c
 * @brief Tests for the enemy state machine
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

#include "enemy.h"
#include <assert.h>
#include <math.h>

// Tolerance for float comparisons.
#define EPS 0.001f

/**
 * @brief A fresh enemy with 10 HP, sight 100 and range 20
 *
 * @param none
 * @return enemy
 */
static enemy_t make(void) {
  enemy_t e;
  enemy_init(&e, (Vector2){0, 0}, 10.0f, 100.0f, 20.0f);
  return e;
}

/**
 * @brief Init starts idle with no velocity
 *
 * @param none
 * @return none
 */
static void test_init(void) {
  enemy_t e = make();
  assert(e.state == ES_IDLE && e.hp == 10.0f);
  assert(e.vel.x == 0.0f && e.vel.y == 0.0f);
}

/**
 * @brief The enemy chases a player it can see
 *
 * @param none
 * @return none
 */
static void test_chase(void) {
  enemy_t e = make();
  enemy_update(&e, (Vector2){50, 0}, 0.1f);
  assert(e.state == ES_CHASE && e.pos.x > 0.0f);
}

/**
 * @brief A distant player is ignored
 *
 * @param none
 * @return none
 */
static void test_idle(void) {
  enemy_t e = make();
  enemy_update(&e, (Vector2){500, 0}, 0.1f);
  assert(e.state == ES_IDLE && e.pos.x == 0.0f);
}

/**
 * @brief A close player is attacked
 *
 * @param none
 * @return none
 */
static void test_attack(void) {
  enemy_t e = make();
  enemy_update(&e, (Vector2){10, 0}, 0.1f);
  assert(e.state == ES_ATTACK);
}

/**
 * @brief A far player is ignored
 *
 * @param none
 * @return none
 */
static void test_unseen(void) {
  enemy_t e = make();
  enemy_update(&e, (Vector2){500, 0}, 0.0f);
  assert(e.state == ES_IDLE);
  assert(!enemy_in_range(&e, (Vector2){500, 0}));
}

/**
 * @brief A dead enemy stops moving and never comes back
 *
 * @param none
 * @return none
 */
static void test_death(void) {
  enemy_t e = make();
  e.hp = 0.0f;
  enemy_update(&e, (Vector2){10, 0}, 0.1f);
  assert(enemy_dead(&e) && e.state == ES_DEAD);
}

/**
 * @brief A dead enemy does not move on further updates
 *
 * @param none
 * @return none
 */
static void test_dead_stays(void) {
  enemy_t e = make();
  e.hp = 0.0f;
  enemy_update(&e, (Vector2){50, 0}, 0.1f);
  Vector2 p = e.pos;
  enemy_update(&e, (Vector2){50, 0}, 0.1f);
  assert(e.pos.x == p.x && e.pos.y == p.y);
}

/**
 * @brief Killing after an update still leaves it dead
 *
 * @param none
 * @return none
 */
static void test_die_after(void) {
  enemy_t e = make();
  enemy_update(&e, (Vector2){50, 0}, 0.1f);
  e.hp = 0.0f;
  enemy_update(&e, (Vector2){50, 0}, 0.1f);
  assert(enemy_dead(&e));
}

/**
 * @brief One second of chasing covers 60 units
 *
 * @param none
 * @return none
 */
static void test_speed(void) {
  enemy_t e = make();
  enemy_update(&e, (Vector2){90, 0}, 1.0f);
  assert(fabsf(e.pos.x - 60.0f) < EPS);
}

/**
 * @brief A long step stops at the player instead of passing it
 *
 * @param none
 * @return none
 */
static void test_no_overshoot(void) {
  enemy_t e = make();
  enemy_update(&e, (Vector2){50, 0}, 1.0f);
  assert(fabsf(e.pos.x - 50.0f) < EPS);
}

/**
 * @brief Swings that land in some 60 Hz steps
 *
 * @param player player position
 * @param steps steps to run
 * @return landed swings
 */
static int count_hits(Vector2 player, int steps) {
  enemy_t e = make();
  int hits = 0;
  for (int i = 0; i < steps; ++i)
    hits += enemy_update(&e, player, 1.0f / 60.0f);
  return hits;
}

/**
 * @brief Standing in range, a swing lands about twice a second
 *
 * @param none
 * @return none
 */
static void test_swings(void) {
  int hits = count_hits((Vector2){10, 0}, 600);
  assert(hits >= 18 && hits <= 20);
}

/**
 * @brief Leaving the range cancels the swing
 *
 * @param none
 * @return none
 */
static void test_step_back(void) {
  enemy_t e = make();
  assert(!enemy_update(&e, (Vector2){10, 0}, 0.3f));
  assert(!enemy_update(&e, (Vector2){60, 0}, 0.3f));
  assert(e.state == ES_CHASE);
}

/**
 * @brief The enemy walks to the waypoint, not to the player
 *
 * @param none
 * @return none
 */
static void test_waypoint(void) {
  enemy_t e = make();
  enemy_update_to(&e, (Vector2){50, 0}, (Vector2){0, 40}, 0.1f);
  assert(e.pos.x == 0.0f && fabsf(e.pos.y - 6.0f) < EPS);
}

int main(void) {
  test_init(), test_chase();
  test_idle(), test_attack();
  test_unseen(), test_death(), test_dead_stays();
  test_die_after(), test_speed(), test_no_overshoot();
  test_swings(), test_step_back(), test_waypoint();
  return 0;
}
