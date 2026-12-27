/**
 * @file health_test.c
 * @brief Tests for health and armor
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

#include "health.h"
#include <assert.h>
#include <math.h>

// Tolerance for float comparisons.
#define EPS 0.001f

/**
 * @brief Init clamps to the caps
 *
 * @param none
 * @return none
 */
static void test_init(void) {
  health_t h;
  health_init(&h, 250.0f, -5.0f, 2.0f);
  assert(h.hp == HEALTH_MAX && h.armor == 0.0f && h.absorb == 1.0f);
}

/**
 * @brief Without armor every point comes from health
 *
 * @param none
 * @return none
 */
static void test_no_armor(void) {
  health_t h;
  health_init(&h, 100.0f, 0.0f, 0.5f);
  assert(fabsf(health_damage(&h, 20.0f) - 20.0f) < EPS);
  assert(fabsf(h.hp - 80.0f) < EPS);
}

/**
 * @brief Armor takes its share and wears down
 *
 * @param none
 * @return none
 */
static void test_armor(void) {
  health_t h;
  health_init(&h, 100.0f, 100.0f, 0.5f);
  assert(fabsf(health_damage(&h, 20.0f) - 10.0f) < EPS);
  assert(fabsf(h.hp - 90.0f) < EPS && fabsf(h.armor - 90.0f) < EPS);
}

/**
 * @brief When armor runs short the rest hits health
 *
 * @param none
 * @return none
 */
static void test_armor_short(void) {
  health_t h;
  health_init(&h, 100.0f, 5.0f, 0.5f);
  assert(fabsf(health_damage(&h, 20.0f) - 15.0f) < EPS);
  assert(h.armor == 0.0f && fabsf(h.hp - 85.0f) < EPS);
}

/**
 * @brief Overkill floors both at zero
 *
 * @param none
 * @return none
 */
static void test_overkill(void) {
  health_t h;
  health_init(&h, 30.0f, 30.0f, 0.5f);
  assert(fabsf(health_damage(&h, 500.0f) - 30.0f) < EPS);
  assert(h.hp == 0.0f && h.armor == 0.0f && health_dead(&h));
}

/**
 * @brief Zero and negative damage do nothing
 *
 * @param none
 * @return none
 */
static void test_ignored(void) {
  health_t h;
  health_init(&h, 50.0f, 50.0f, 0.5f);
  assert(health_damage(&h, 0.0f) == 0.0f && health_damage(&h, -9.0f) == 0.0f);
  assert(h.hp == 50.0f && h.armor == 50.0f);
}

/**
 * @brief Healing and armor stop at the caps
 *
 * @param none
 * @return none
 */
static void test_caps(void) {
  health_t h;
  health_init(&h, 90.0f, 90.0f, 0.5f);
  health_heal(&h, 50.0f), health_add_armor(&h, 50.0f);
  assert(h.hp == HEALTH_MAX && h.armor == ARMOR_MAX);
}

/**
 * @brief The fraction and death follow health
 *
 * @param none
 * @return none
 */
static void test_fraction(void) {
  health_t h;
  health_init(&h, 25.0f, 0.0f, 0.0f);
  assert(fabsf(health_fraction(&h) - 0.25f) < EPS && !health_dead(&h));
  health_damage(&h, 25.0f);
  assert(health_fraction(&h) == 0.0f && health_dead(&h));
}

int main(void) {
  test_init(), test_no_armor();
  test_armor(), test_armor_short();
  test_overkill(), test_ignored();
  test_caps(), test_fraction();
  return 0;
}
