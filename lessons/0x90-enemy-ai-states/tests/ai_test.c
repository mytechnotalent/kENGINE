/**
 * @file ai_test.c
 * @brief Tests for the enemy AI states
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

#include "ai.h"
#include <assert.h>
#include <math.h>

// Tolerance for float comparisons.
#define EPS 0.001f

// Patrol waypoints for the tests.
static const Vector2 PTS[] = {{100, 100}, {200, 100}};

/**
 * @brief A fresh AI patrolling between two points
 *
 * @param none
 * @return ai
 */
static ai_t make(void) {
  ai_t a;
  ai_init(&a, (Vector2){100, 100}, PTS, 2);
  return a;
}

/**
 * @brief Init starts patrolling at the first waypoint
 *
 * @param none
 * @return none
 */
static void test_init(void) {
  ai_t a = make();
  assert(a.state == AI_PATROL && a.patrol == 0);
  assert(a.pos.x == 100.0f && a.pos.y == 100.0f);
}

/**
 * @brief A seen player starts a chase
 *
 * @param none
 * @return none
 */
static void test_chase(void) {
  ai_t a = make();
  ai_update(&a, (Vector2){150, 100}, true, 0.1f);
  assert(a.state == AI_CHASE && a.last.x == 150.0f);
  assert(a.pos.x > 100.0f);
}

/**
 * @brief A close seen player attacks
 *
 * @param none
 * @return none
 */
static void test_attack(void) {
  ai_t a = make();
  ai_update(&a, (Vector2){105, 100}, true, 0.1f);
  assert(a.state == AI_ATTACK);
  assert(ai_pursuing(&a));
}

/**
 * @brief Losing sight after a chase starts a search
 *
 * @param none
 * @return none
 */
static void test_search(void) {
  ai_t a = make();
  ai_update(&a, (Vector2){150, 100}, true, 0.1f);
  ai_update(&a, (Vector2){150, 100}, false, 0.1f);
  assert(a.state == AI_SEARCH);
}

/**
 * @brief A search ends back in patrol
 *
 * @param none
 * @return none
 */
static void test_search_ends(void) {
  ai_t a = make();
  ai_update(&a, (Vector2){150, 100}, true, 0.1f);
  ai_update(&a, (Vector2){150, 100}, false, 0.1f);
  for (int i = 0; i < 40; ++i)
    ai_update(&a, (Vector2){999, 999}, false, 0.1f);
  assert(a.state == AI_PATROL);
}

/**
 * @brief A heard but unseen player makes the enemy stop and listen
 *
 * @param none
 * @return none
 */
static void test_alert_hear(void) {
  ai_t a = make();
  ai_update(&a, (Vector2){110, 100}, false, 0.1f);
  assert(a.state == AI_ALERT);
}

/**
 * @brief A chase that loses the player ends in patrol again
 *
 * @param none
 * @return none
 */
static void test_alert_patrol(void) {
  ai_t a = make();
  ai_update(&a, (Vector2){110, 100}, true, 0.1f);
  for (int i = 0; i < 25; ++i)
    ai_update(&a, (Vector2){999, 999}, false, 0.1f);
  assert(a.state == AI_PATROL);
}

/**
 * @brief Patrol advances to the next waypoint
 *
 * @param none
 * @return none
 */
static void test_patrol(void) {
  ai_t a = make();
  for (int i = 0; i < 20; ++i)
    ai_update(&a, (Vector2){999, 999}, false, 0.1f);
  assert(a.patrol == 1);
}

/**
 * @brief Update an unseen player at one place for some steps
 *
 * @param a ai
 * @param player player position
 * @param steps steps of a tenth of a second
 * @return none
 */
static void unseen(ai_t *a, Vector2 player, int steps) {
  for (int i = 0; i < steps; ++i)
    ai_update(a, player, false, 0.1f);
}

/**
 * @brief A noise that goes on is investigated
 *
 * @param none
 * @return none
 */
static void test_alert_search(void) {
  ai_t a = make();
  unseen(&a, (Vector2){250, 100}, 1);
  assert(a.state == AI_ALERT && a.pos.x == 100.0f);
  unseen(&a, (Vector2){250, 100}, 20);
  assert(a.state == AI_SEARCH && a.last.x == 250.0f && a.pos.x > 100.0f);
}

/**
 * @brief A noise that stops sends the enemy back to its patrol
 *
 * @param none
 * @return none
 */
static void test_alert_ends(void) {
  ai_t a = make();
  unseen(&a, (Vector2){250, 100}, 1);
  assert(a.state == AI_ALERT);
  unseen(&a, (Vector2){999, 999}, 20);
  assert(a.state == AI_PATROL);
}

/**
 * @brief A search lasts its full two seconds
 *
 * @param none
 * @return none
 */
static void test_search_time(void) {
  ai_t a = make();
  ai_update(&a, (Vector2){200, 100}, true, 0.1f);
  unseen(&a, (Vector2){999, 999}, 18);
  assert(a.state == AI_SEARCH);
  unseen(&a, (Vector2){999, 999}, 4);
  assert(a.state == AI_PATROL);
}

/**
 * @brief An attack ends after its time instead of starting over
 *
 * @param none
 * @return none
 */
static void test_attack_ends(void) {
  ai_t a = make();
  int ended = 0;
  for (int i = 0; i < 100; ++i, ended += a.state == AI_CHASE)
    ai_update(&a, (Vector2){105, 100}, true, 0.1f);
  assert(ended >= 10);
}

/**
 * @brief Without waypoints the enemy stands guard
 *
 * @param none
 * @return none
 */
static void test_no_points(void) {
  ai_t a;
  ai_init(&a, (Vector2){100, 100}, PTS, 0);
  unseen(&a, (Vector2){999, 999}, 10);
  assert(a.npts == 1 && a.pos.x == 100.0f && a.pos.y == 100.0f);
}

/**
 * @brief Hearing reaches farther than sight
 *
 * @param none
 * @return none
 */
static void test_senses(void) { assert(AI_HEAR > AI_SIGHT); }

/**
 * @brief Run the tests of the timed states
 *
 * @param none
 * @return none
 */
static void run_timed(void) {
  test_alert_search(), test_alert_ends();
  test_search_time(), test_attack_ends();
  test_no_points(), test_senses();
}

int main(void) {
  test_init(), test_chase();
  test_attack(), test_search();
  test_search_ends(), test_alert_hear();
  test_alert_patrol(), test_patrol();
  run_timed();
  return 0;
}
