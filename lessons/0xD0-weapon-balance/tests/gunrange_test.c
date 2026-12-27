/**
 * @file gunrange_test.c
 * @brief Tests for the firing range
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

#include "gunrange.h"
#include <assert.h>
#include <math.h>
#include <string.h>

/**
 * @brief Whether two numbers are close enough
 *
 * @param a first number
 * @param b second number
 * @param off largest difference
 * @return true when they differ by at most off
 */
static bool near(float a, float b, float off) { return fabsf(a - b) <= off; }

/**
 * @brief The pistol hits a grunt at every distance of the tables
 *
 * @param none
 * @return none
 */
static void test_pistol(void) {
  for (int d = 0; d < RANGE_COUNT; ++d) {
    range_rate_t r = range_rate(WEAPON_PISTOL, K_GRUNT, RANGE_AT[d]);
    assert(near(r.share, 1.0f, 0.001f) && near(r.per_shot, 12.0f, 0.01f));
    assert(near(r.paper, 12.0f / 0.35f, 0.01f) && near(r.real, r.paper, 1.0f));
  }
}

/**
 * @brief The shotgun loses damage with every step away
 *
 * @param none
 * @return none
 */
static void test_spread(void) {
  float last = 1.01f;
  for (int d = 0; d < RANGE_COUNT; ++d) {
    float share = range_rate(WEAPON_SHOTGUN, K_GRUNT, RANGE_AT[d]).share;
    assert(share < last), last = share;
  }
  assert(last < 0.5f);
}

/**
 * @brief The chaingun fires every seventh step instead of every sixth
 *
 * @param none
 * @return none
 */
static void test_rounding(void) {
  range_rate_t r = range_rate(WEAPON_CHAINGUN, K_GRUNT, 2.0f);
  assert(near(r.share, 1.0f, 0.001f));
  assert(near(r.real, 11.0f * 60.0f / 7.0f, 1.0f));
  assert(r.real < 0.9f * r.paper);
}

/**
 * @brief A wide target loses less to a rocket and more to a shotgun
 *
 * @param none
 * @return none
 */
static void test_rocket(void) {
  float grunt = range_rate(WEAPON_LAUNCHER, K_GRUNT, 5.0f).per_shot;
  float boss = range_rate(WEAPON_LAUNCHER, K_BOSS, 5.0f).per_shot;
  assert(grunt > 70.0f && grunt < 85.0f);
  assert(boss > 55.0f && boss < 67.0f);
  assert(range_rate(WEAPON_SHOTGUN, K_BOSS, 9.0f).share > 0.95f);
}

/**
 * @brief Shots to kill follow from health and damage
 *
 * @param none
 * @return none
 */
static void test_kill(void) {
  for (int k = K_GRUNT; k <= K_BOSS; ++k) {
    range_kill_t r = range_kill(WEAPON_PISTOL, (kind_t)k, 5.0f);
    float shots = ceilf(KINDS[k].hp / WEAPONS[WEAPON_PISTOL].damage);
    assert(r.kills == RANGE_RUNS && near(r.shots, shots, 0.01f));
    assert(near(r.seconds, (shots - 1.0f) * 0.35f, 0.05f));
  }
}

/**
 * @brief The same question gets the same answer
 *
 * @param none
 * @return none
 */
static void test_repeat(void) {
  range_kill_t a = range_kill(WEAPON_SHOTGUN, K_IMP, 9.0f);
  range_kill(WEAPON_CHAINGUN, K_HOUND, 14.0f);
  range_kill_t b = range_kill(WEAPON_SHOTGUN, K_IMP, 9.0f);
  assert(a.shots == b.shots && a.seconds == b.seconds && a.kills == b.kills);
}

int main(void) {
  assert(range_open());
  test_pistol(), test_spread(), test_rounding();
  test_rocket(), test_kill(), test_repeat();
  return 0;
}
