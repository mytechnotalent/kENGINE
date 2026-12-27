/**
 * @file supply_test.c
 * @brief Tests for the ammunition counters
 * @author Kevin Thomas
 * @date December 26, 2026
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

#include "supply.h"
#include <assert.h>

// One campaign with new players and one with a carried player.
static supply_t fresh[CAMPAIGN_COUNT], carried[CAMPAIGN_COUNT];

/**
 * @brief No round appears or vanishes in the books
 *
 * @param s campaign
 * @return none
 */
static void check_books(const supply_t *s) {
  for (int i = 0; i < CAMPAIGN_COUNT * AMMO_COUNT; ++i) {
    const rounds_t *r = &s[i / AMMO_COUNT].ammo[i % AMMO_COUNT];
    assert(r->start + r->found - r->used == r->left);
    assert(r->found >= 0 && r->found <= r->placed && r->used >= 0);
    assert(r->left >= 0 && r->left <= AMMO_MAX[i % AMMO_COUNT]);
  }
}

/**
 * @brief A new player has 50 bullets, a carried one what was left
 *
 * @param none
 * @return none
 */
static void test_start(void) {
  for (int i = 0; i < CAMPAIGN_COUNT; ++i)
    assert(fresh[i].ammo[AMMO_BULLETS].start == 50);
  for (int i = 1; i < CAMPAIGN_COUNT; ++i)
    for (int a = 0; a < AMMO_COUNT; ++a)
      assert(carried[i].ammo[a].start == carried[i - 1].ammo[a].left);
}

/**
 * @brief The level itself is the same for both players
 *
 * @param none
 * @return none
 */
static void test_placed(void) {
  assert(fresh[0].ammo[AMMO_BULLETS].placed == 40);
  assert(fresh[0].ammo[AMMO_SHELLS].placed == 24 && fresh[0].need == 275.0f);
  for (int i = 0; i < CAMPAIGN_COUNT; ++i)
    for (int a = 0; a < AMMO_COUNT; ++a)
      assert(fresh[i].ammo[a].placed == carried[i].ammo[a].placed);
}

/**
 * @brief Nobody runs dry: the levels offer at least twice the damage needed
 *
 * @param none
 * @return none
 */
static void test_enough(void) {
  for (int i = 0; i < CAMPAIGN_COUNT; ++i) {
    assert(fresh[i].empty == 0 && carried[i].empty == 0);
    assert(fresh[i].have > 2.0f * fresh[i].need);
  }
}

/**
 * @brief The finding of the chapter: bullets are at the cap before level five
 *
 * When this fails, bullets have become scarcer. Update the chapter then.
 *
 * @param none
 * @return none
 */
static void test_too_many(void) {
  assert(carried[4].ammo[AMMO_BULLETS].start == AMMO_MAX[AMMO_BULLETS]);
  assert(carried[5].ammo[AMMO_BULLETS].start == AMMO_MAX[AMMO_BULLETS]);
}

/**
 * @brief The cover is a plain division that survives a zero
 *
 * @param none
 * @return none
 */
static void test_cover(void) {
  assert(supply_cover(&(rounds_t){.start = 10, .placed = 20, .used = 10}) == 3);
  assert(supply_cover(&(rounds_t){.start = 10}) == 0.0f);
}

int main(void) {
  assert(supply_campaign(1, true, fresh) && supply_campaign(1, false, carried));
  check_books(fresh), check_books(carried);
  test_start(), test_placed(), test_enough(), test_too_many(), test_cover();
  assert(supply_campaign(0, true, fresh) && supply_campaign(2, true, carried));
  check_books(fresh), check_books(carried);
  return 0;
}
