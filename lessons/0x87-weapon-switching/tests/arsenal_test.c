/**
 * @file arsenal_test.c
 * @brief Tests for the weapon arsenal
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

#include "arsenal.h"
#include <assert.h>
#include <stddef.h>

/**
 * @brief A weapon with the given magazine
 *
 * @param mag magazine size
 * @return weapon
 */
static weapon_t gun(int mag) {
  weapon_t w;
  weapon_init(&w, mag, 0.2f, 1.0f);
  return w;
}

/**
 * @brief An arsenal holding a 12-round and a 6-round gun
 *
 * @param a arsenal to fill
 * @return none
 */
static void two_guns(arsenal_t *a) {
  weapon_t p = gun(12), s = gun(6);
  arsenal_init(a);
  arsenal_add(a, 0, &p);
  arsenal_add(a, 1, &s);
}

/**
 * @brief A new arsenal is empty with no active weapon
 *
 * @param none
 * @return none
 */
static void test_init(void) {
  arsenal_t a;
  arsenal_init(&a);
  assert(a.active == -1 && arsenal_owned(&a) == 0);
  assert(arsenal_active(&a) == NULL);
}

/**
 * @brief The first add activates and fills a slot
 *
 * @param none
 * @return none
 */
static void test_add(void) {
  arsenal_t a;
  weapon_t w = gun(8);
  arsenal_init(&a);
  assert(arsenal_add(&a, 2, &w));
  assert(a.active == 2 && arsenal_owned(&a) == 1);
  assert(!arsenal_add(&a, ARSENAL_MAX, &w));
}

/**
 * @brief Duplicate and out-of-range adds are refused
 *
 * @param none
 * @return none
 */
static void test_add_rejects(void) {
  arsenal_t a;
  weapon_t w = gun(8);
  arsenal_init(&a);
  assert(arsenal_add(&a, 2, &w));
  assert(!arsenal_add(&a, 2, &w));
  assert(!arsenal_add(&a, -1, &w));
}

/**
 * @brief An owned slot can be selected
 *
 * @param none
 * @return none
 */
static void test_select(void) {
  arsenal_t a;
  weapon_t w = gun(6);
  arsenal_init(&a);
  arsenal_add(&a, 1, &w);
  assert(arsenal_select(&a, 1));
}

/**
 * @brief Unowned and out-of-range slots are refused
 *
 * @param none
 * @return none
 */
static void test_select_rejects(void) {
  arsenal_t a;
  weapon_t w = gun(6);
  arsenal_init(&a);
  arsenal_add(&a, 1, &w);
  assert(!arsenal_select(&a, 0) && a.active == 1);
  assert(!arsenal_select(&a, 9) && a.active == 1);
}

/**
 * @brief Switching away keeps the other weapon's ammo
 *
 * @param none
 * @return none
 */
static void test_state_kept(void) {
  arsenal_t a;
  two_guns(&a);
  assert(weapon_fire(arsenal_active(&a)));
  arsenal_select(&a, 1);
  assert(weapon_ammo(arsenal_active(&a)) == 6);
}

/**
 * @brief Switching back finds the fired round still missing
 *
 * @param none
 * @return none
 */
static void test_state_restored(void) {
  arsenal_t a;
  two_guns(&a);
  weapon_fire(arsenal_active(&a));
  arsenal_select(&a, 1);
  arsenal_select(&a, 0);
  assert(weapon_ammo(arsenal_active(&a)) == 11);
}

/**
 * @brief Update half a second and report the holstered gun
 *
 * @param a arsenal
 * @return true when slot 0 is ready again
 */
static bool ticked(arsenal_t *a) {
  arsenal_update(a, 0.5f);
  return a->slots[0].state == WEAPON_READY;
}

/**
 * @brief Holstered weapons keep ticking their timers
 *
 * @param none
 * @return none
 */
static void test_background_update(void) {
  arsenal_t a;
  two_guns(&a);
  weapon_fire(arsenal_active(&a));
  arsenal_select(&a, 1);
  assert(a.slots[0].state == WEAPON_FIRING);
  assert(ticked(&a));
}

/**
 * @brief An arsenal with weapons at slots 1 and 3
 *
 * @param a arsenal to fill
 * @return none
 */
static void two_slots(arsenal_t *a) {
  weapon_t w = gun(4);
  arsenal_init(a);
  arsenal_add(a, 1, &w);
  arsenal_add(a, 3, &w);
}

/**
 * @brief Cycling visits the owned slots in order
 *
 * @param none
 * @return none
 */
static void test_next(void) {
  arsenal_t a;
  two_slots(&a);
  assert(a.active == 1);
  arsenal_next(&a);
  assert(a.active == 3);
}

/**
 * @brief Cycling wraps around and skips unowned slots
 *
 * @param none
 * @return none
 */
static void test_next_wraps(void) {
  arsenal_t a;
  two_slots(&a);
  arsenal_next(&a);
  arsenal_next(&a);
  assert(a.active == 1);
}

int main(void) {
  test_init(), test_add(), test_add_rejects();
  test_select(), test_select_rejects();
  test_state_kept(), test_state_restored();
  test_background_update();
  test_next(), test_next_wraps();
  return 0;
}
