/**
 * @file pistol_test.c
 * @brief Tests for the pistol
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

#include "pistol.h"
#include "raymath.h"
#include <assert.h>
#include <math.h>

// Tolerance for float comparisons.
#define EPS 0.001f

/**
 * @brief A fresh pistol
 *
 * @param none
 * @return pistol
 */
static pistol_t make(void) {
  pistol_t p;
  pistol_init(&p, 7);
  return p;
}

/**
 * @brief Init loads the magazine and clears the trigger
 *
 * @param none
 * @return none
 */
static void test_init(void) {
  pistol_t p = make();
  assert(p.gun.ammo == PISTOL_MAG && p.gun.state == WEAPON_READY);
  assert(!p.held && p.deviation == 0.0f);
}

/**
 * @brief Angle between two vectors
 *
 * @param a first
 * @param b second
 * @return angle in radians
 */
static float angle_between(Vector2 a, Vector2 b) {
  return atan2f(a.x * b.y - a.y * b.x, a.x * b.x + a.y * b.y);
}

/**
 * @brief One shot per press, no matter how long the trigger is held
 *
 * @param none
 * @return none
 */
static void test_semi_auto(void) {
  pistol_t p = make();
  assert(pistol_pull(&p, true));
  assert(!pistol_pull(&p, true));
}

/**
 * @brief A held trigger does not fire after the cooldown, a new press does
 *
 * @param none
 * @return none
 */
static void test_semi_auto_after_cooldown(void) {
  pistol_t p = make();
  pistol_pull(&p, true);
  pistol_update(&p, 1.0f);
  assert(!pistol_pull(&p, true));
  assert(!pistol_pull(&p, false));
  assert(pistol_pull(&p, true));
}

/**
 * @brief The cooldown blocks a press
 *
 * @param none
 * @return none
 */
static void test_cooldown(void) {
  pistol_t p = make();
  pistol_pull(&p, true);
  pistol_pull(&p, false);
  assert(!pistol_pull(&p, true));
}

/**
 * @brief A press after the cooldown fires
 *
 * @param none
 * @return none
 */
static void test_cooldown_over(void) {
  pistol_t p = make();
  pistol_pull(&p, true);
  pistol_update(&p, PISTOL_FIRE);
  pistol_pull(&p, false);
  assert(pistol_pull(&p, true));
}

/**
 * @brief Reload when the magazine is empty
 *
 * @param p pistol
 * @return none
 */
static void refill(pistol_t *p) {
  if (p->gun.ammo > 0)
    return;
  weapon_reload(&p->gun), pistol_update(p, PISTOL_RELOAD);
}

/**
 * @brief One shot-and-recover cycle
 *
 * @param p pistol
 * @param lo lowest deviation seen, updated
 * @param hi highest deviation seen, updated
 * @return none
 */
static void cycle(pistol_t *p, float *lo, float *hi) {
  if (pistol_pull(p, true))
    *lo = fminf(*lo, p->deviation), *hi = fmaxf(*hi, p->deviation);
  pistol_pull(p, false);
  pistol_update(p, 1.0f);
  assert(fabsf(p->deviation) <= PISTOL_SPREAD + EPS);
  refill(p);
}

/**
 * @brief Every shot's deviation stays inside the spread and varies
 *
 * @param none
 * @return none
 */
static void test_spread(void) {
  pistol_t p = make();
  float lo = 1.0f, hi = -1.0f;
  for (int i = 0; i < 200; ++i)
    cycle(&p, &lo, &hi);
  assert(hi > lo && hi > 0.0f && lo < 0.0f);
}

/**
 * @brief The shot direction is the aim rotated within the spread
 *
 * @param none
 * @return none
 */
static void test_shot_dir(void) {
  pistol_t p = make();
  Vector2 aim = {0, -1};
  assert(pistol_pull(&p, true));
  Vector2 d = pistol_shot_dir(&p, aim);
  assert(fabsf(Vector2Length(d) - 1.0f) < EPS);
}

/**
 * @brief The shot direction is turned by exactly the deviation
 *
 * @param none
 * @return none
 */
static void test_shot_dir_angle(void) {
  pistol_t p = make();
  Vector2 aim = {0, -1};
  pistol_pull(&p, true);
  Vector2 d = pistol_shot_dir(&p, aim);
  assert(p.deviation != 0.0f);
  assert(fabsf(angle_between(aim, d) - p.deviation) < EPS);
}

/**
 * @brief Fire the whole magazine
 *
 * @param p pistol
 * @return none
 */
static void empty_mag(pistol_t *p) {
  for (int i = 0; i < PISTOL_MAG; ++i) {
    assert(pistol_pull(p, true));
    pistol_pull(p, false);
    pistol_update(p, PISTOL_FIRE);
  }
}

/**
 * @brief An empty magazine refuses to fire
 *
 * @param none
 * @return none
 */
static void test_empty(void) {
  pistol_t p = make();
  empty_mag(&p);
  assert(!pistol_pull(&p, true) && p.gun.ammo == 0);
}

int main(void) {
  test_init(), test_semi_auto(), test_semi_auto_after_cooldown();
  test_cooldown(), test_cooldown_over(), test_spread();
  test_shot_dir(), test_shot_dir_angle(), test_empty();
  return 0;
}
