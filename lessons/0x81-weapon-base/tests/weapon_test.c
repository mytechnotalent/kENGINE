/**
 * @file weapon_test.c
 * @brief Tests for the weapon state machine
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

#include "weapon.h"
#include <assert.h>
#include <math.h>

// Tolerance for float comparisons.
#define EPS 0.001f

/**
 * @brief A fresh weapon: 8 rounds, 0.25 s between shots, 1 s reload
 *
 * @param none
 * @return weapon
 */
static weapon_t make(void) {
  weapon_t w;
  weapon_init(&w, 8, 0.25f, 1.0f);
  return w;
}

/**
 * @brief Init fills the magazine and starts ready
 *
 * @param none
 * @return none
 */
static void test_init(void) {
  weapon_t w = make();
  assert(weapon_ammo(&w) == 8 && w.mag == 8);
  assert(w.state == WEAPON_READY && w.timer == 0.0f);
}

/**
 * @brief A shot consumes a round and the cooldown blocks the next
 *
 * @param none
 * @return none
 */
static void test_fire(void) {
  weapon_t w = make();
  assert(weapon_fire(&w) && weapon_ammo(&w) == 7);
  assert(!weapon_fire(&w));
  weapon_update(&w, 0.25f);
  assert(weapon_fire(&w) && weapon_ammo(&w) == 6);
}

/**
 * @brief An empty magazine refuses to fire
 *
 * @param none
 * @return none
 */
static void test_empty(void) {
  weapon_t w = make();
  for (int i = 0; i < 8; ++i) {
    assert(weapon_fire(&w));
    weapon_update(&w, 0.25f);
  }
  assert(!weapon_fire(&w) && weapon_ammo(&w) == 0);
}

/**
 * @brief A reload refills after its time and blocks firing meanwhile
 *
 * @param none
 * @return none
 */
/**
 * @brief A weapon reloading after one shot
 *
 * @param none
 * @return weapon
 */
static weapon_t reloading(void) {
  weapon_t w = make();
  weapon_fire(&w);
  weapon_reload(&w);
  return w;
}

/**
 * @brief A reload blocks firing
 *
 * @param none
 * @return none
 */
static void test_reload(void) {
  weapon_t w = reloading();
  assert(w.state == WEAPON_RELOADING);
  assert(!weapon_fire(&w));
}

/**
 * @brief Half the reload time leaves the magazine short
 *
 * @param none
 * @return none
 */
static void test_reload_half(void) {
  weapon_t w = reloading();
  weapon_update(&w, 0.5f);
  assert(weapon_ammo(&w) == 7);
}

/**
 * @brief A finished reload refills and readies
 *
 * @param none
 * @return none
 */
static void test_reload_done(void) {
  weapon_t w = reloading();
  weapon_update(&w, 1.0f);
  assert(weapon_ammo(&w) == 8 && w.state == WEAPON_READY);
}

/**
 * @brief A full magazine ignores reload
 *
 * @param none
 * @return none
 */
static void test_reload_full(void) {
  weapon_t w = make();
  weapon_reload(&w);
  assert(w.state == WEAPON_READY);
}

/**
 * @brief A reload keeps its timer when requested again
 *
 * @param none
 * @return none
 */
static void test_reload_rules(void) {
  weapon_t w = reloading();
  weapon_update(&w, 0.5f);
  weapon_reload(&w);
  assert(fabsf(w.timer - 0.5f) < EPS);
}

int main(void) {
  test_init(), test_fire();
  test_empty(), test_reload(), test_reload_half(), test_reload_done();
  test_reload_full(), test_reload_rules();
  return 0;
}
