/**
 * @file boss_test.c
 * @brief Tests for the boss fight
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

#include "boss.h"
#include "volley.h"
#include <assert.h>
#include <math.h>
#include <stdlib.h>

// Tolerance for float comparisons.
#define EPS 0.001f

/**
 * @brief Init starts at phase one with full health
 *
 * @param none
 * @return none
 */
static void test_init(void) {
  boss_t b;
  boss_init(&b, (Vector2){100, 100}, 100.0f);
  assert(b.phase == PHASE_ONE && b.hp == 100.0f);
  assert(b.max_hp == 100.0f && !boss_dead(&b));
}

/**
 * @brief Phase one at full health
 *
 * @param none
 * @return none
 */
static void test_phase_one(void) {
  boss_t b;
  boss_init(&b, (Vector2){100, 100}, 100.0f);
  assert(b.phase == PHASE_ONE);
  boss_hurt(&b, 10.0f);
  assert(b.phase == PHASE_ONE);
}

/**
 * @brief Crossing 66 percent moves to phase two
 *
 * @param none
 * @return none
 */
static void test_phase_two(void) {
  boss_t b;
  boss_init(&b, (Vector2){100, 100}, 100.0f);
  boss_hurt(&b, 40.0f);
  assert(b.phase == PHASE_TWO);
}

/**
 * @brief Crossing 33 percent moves to phase three
 *
 * @param none
 * @return none
 */
static void test_phase_three(void) {
  boss_t b;
  boss_init(&b, (Vector2){100, 100}, 100.0f);
  boss_hurt(&b, 70.0f);
  assert(b.phase == PHASE_THREE);
}

/**
 * @brief Phase one cannot be re-entered
 *
 * @param none
 * @return none
 */
static void test_no_revert(void) {
  boss_t b;
  boss_init(&b, (Vector2){100, 100}, 100.0f);
  boss_hurt(&b, 40.0f);
  assert(b.phase == PHASE_TWO);
  boss_hurt(&b, -10.0f);
  assert(b.phase == PHASE_TWO);
}

/**
 * @brief Zero health kills the boss
 *
 * @param none
 * @return none
 */
static void test_death(void) {
  boss_t b;
  boss_init(&b, (Vector2){100, 100}, 100.0f);
  boss_hurt(&b, 100.0f);
  assert(boss_dead(&b) && b.phase == PHASE_DEAD);
  assert(b.hp == 0.0f);
}

/**
 * @brief A dead boss does not update
 *
 * @param none
 * @return none
 */
static void test_dead_stays(void) {
  boss_t b;
  boss_init(&b, (Vector2){100, 100}, 100.0f);
  boss_hurt(&b, 100.0f);
  Vector2 p = b.pos;
  boss_update(&b, (Vector2){500, 500}, 0.1f);
  assert(b.pos.x == p.x && b.pos.y == p.y);
}

/**
 * @brief A player in reach is warned before anything lands
 *
 * @param none
 * @return none
 */
static void test_telegraph(void) {
  boss_t b;
  boss_init(&b, (Vector2){100, 100}, 100.0f);
  boss_update(&b, (Vector2){120, 100}, 0.1f);
  assert(boss_telegraph(&b));
}

/**
 * @brief A boss at 100,100 in a given phase, past its stagger
 *
 * @param hurt damage taken first
 * @return boss
 */
static boss_t make(float hurt) {
  boss_t b;
  boss_init(&b, (Vector2){100, 100}, 100.0f);
  boss_hurt(&b, hurt);
  b.stagger = 0.0f;
  return b;
}

/**
 * @brief Phase three warns in melee reach only
 *
 * @param none
 * @return none
 */
static void test_telegraph_phase3(void) {
  boss_t near = make(70.0f), far = make(70.0f);
  boss_update(&near, (Vector2){130, 100}, 0.1f);
  boss_update(&far, (Vector2){500, 500}, 0.1f);
  assert(boss_telegraph(&near) && !boss_telegraph(&far));
}

/**
 * @brief The boss walks toward a player out of reach
 *
 * @param none
 * @return none
 */
static void test_moves(void) {
  boss_t b = make(0.0f);
  boss_update(&b, (Vector2){700, 100}, 0.1f);
  assert(fabsf(b.pos.x - 104.0f) < EPS && b.pos.y == 100.0f);
}

/**
 * @brief Update until something lands, at most five seconds
 *
 * @param b boss
 * @param player player position
 * @param steps receives the steps taken
 * @return the strike
 */
static strike_t wait_strike(boss_t *b, Vector2 player, int *steps) {
  strike_t s = STRIKE_NONE;
  for (*steps = 0; *steps < 300 && s == STRIKE_NONE; ++*steps)
    s = boss_update(b, player, 1.0f / 60.0f);
  return s;
}

/**
 * @brief Each phase lands its own attack
 *
 * @param none
 * @return none
 */
static void test_strikes(void) {
  int n;
  boss_t one = make(0.0f), two = make(40.0f), three = make(70.0f);
  Vector2 p = {130, 100};
  assert(wait_strike(&one, p, &n) == STRIKE_SHOT);
  assert(wait_strike(&two, p, &n) == STRIKE_FAN);
  assert(wait_strike(&three, p, &n) == STRIKE_MELEE);
}

/**
 * @brief The warning takes 0.9 s and the next attack comes 2.4 s later
 *
 * @param none
 * @return none
 */
static void test_cycle(void) {
  int first, second;
  boss_t b = make(0.0f);
  wait_strike(&b, (Vector2){130, 100}, &first);
  wait_strike(&b, (Vector2){130, 100}, &second);
  assert(abs(first - 55) <= 1 && abs(second - 145) <= 2);
}

/**
 * @brief Stepping away during the warning dodges the melee
 *
 * @param none
 * @return none
 */
static void test_dodge(void) {
  int n;
  boss_t b = make(70.0f);
  boss_update(&b, (Vector2){130, 100}, 0.1f);
  assert(boss_telegraph(&b));
  assert(wait_strike(&b, (Vector2){1700, 100}, &n) == STRIKE_NONE);
}

/**
 * @brief A phase change holds the boss for a second
 *
 * @param none
 * @return none
 */
static void test_stagger(void) {
  boss_t b = make(0.0f);
  boss_hurt(&b, 40.0f);
  boss_update(&b, (Vector2){700, 100}, 0.9f);
  assert(b.pos.x == 100.0f);
  boss_update(&b, (Vector2){700, 100}, 0.2f);
  assert(b.pos.x > 100.0f);
}

/**
 * @brief Death during a warning ends the warning
 *
 * @param none
 * @return none
 */
static void test_death_clears(void) {
  boss_t b = make(0.0f);
  boss_update(&b, (Vector2){130, 100}, 0.1f);
  assert(boss_telegraph(&b));
  boss_hurt(&b, 100.0f);
  assert(boss_dead(&b) && !boss_telegraph(&b));
}

/**
 * @brief Fire a volley and count its hits for two seconds
 *
 * @param player player position
 * @param at point the volley is aimed at
 * @param count shots
 * @return hits
 */
static int volley_hits(Vector2 player, Vector2 at, int count) {
  volley_t v = {0};
  int hits = 0;
  volley_fire(&v, (Vector2){0, 0}, at, count);
  for (int i = 0; i < 120; ++i)
    hits += volley_update(&v, player, 1.0f / 60.0f);
  return hits;
}

/**
 * @brief A shot hits its target once, a fan with one of three, a dodge none
 *
 * @param none
 * @return none
 */
static void test_volley(void) {
  Vector2 p = {200, 0}, aside = {200, 100};
  assert(volley_hits(p, p, 1) == 1);
  assert(volley_hits(p, p, 3) == 1);
  assert(volley_hits(aside, p, 1) == 0);
}

/**
 * @brief Run the tests of the attack cycle
 *
 * @param none
 * @return none
 */
static void run_attacks(void) {
  test_strikes(), test_cycle();
  test_dodge(), test_stagger();
  test_death_clears(), test_volley();
}

int main(void) {
  test_init(), test_phase_one();
  test_phase_two(), test_phase_three();
  test_no_revert(), test_death();
  test_dead_stays(), test_telegraph(), test_telegraph_phase3();
  test_moves(), run_attacks();
  return 0;
}
