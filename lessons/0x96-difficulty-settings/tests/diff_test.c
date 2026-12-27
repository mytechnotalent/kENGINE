/**
 * @file diff_test.c
 * @brief Tests for difficulty settings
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

#include "diff.h"
#include <assert.h>
#include <math.h>
#include <string.h>

// Tolerance for float comparisons.
#define EPS 0.001f

/**
 * @brief Init selects normal
 *
 * @param none
 * @return none
 */
static void test_init(void) {
  difficulty_t d;
  diff_init(&d);
  assert(diff_level(&d) == DIFF_NORMAL);
}

/**
 * @brief Set clamps to the valid range
 *
 * @param none
 * @return none
 */
static void test_set(void) {
  difficulty_t d;
  diff_init(&d);
  diff_set(&d, DIFF_HARD);
  assert(diff_level(&d) == DIFF_HARD);
}

/**
 * @brief Set clamps below the range
 *
 * @param none
 * @return none
 */
static void test_set_low(void) {
  difficulty_t d;
  diff_init(&d);
  diff_set(&d, -1);
  assert(diff_level(&d) == DIFF_EASY);
}

/**
 * @brief Set clamps above the range
 *
 * @param none
 * @return none
 */
static void test_set_high(void) {
  difficulty_t d;
  diff_init(&d);
  diff_set(&d, DIFF_COUNT);
  assert(diff_level(&d) == DIFF_HARD);
}

/**
 * @brief Next cycles through the levels
 *
 * @param none
 * @return none
 */
static void test_next(void) {
  difficulty_t d;
  diff_init(&d);
  diff_next(&d);
  assert(diff_level(&d) == DIFF_HARD);
}

/**
 * @brief Next wraps from hard to easy
 *
 * @param none
 * @return none
 */
static void test_next_wrap(void) {
  difficulty_t d;
  diff_init(&d);
  diff_set(&d, DIFF_HARD);
  diff_next(&d);
  assert(diff_level(&d) == DIFF_EASY);
}

/**
 * @brief Next wraps from easy to normal
 *
 * @param none
 * @return none
 */
static void test_next_wrap2(void) {
  difficulty_t d;
  diff_init(&d);
  diff_set(&d, DIFF_EASY);
  diff_next(&d);
  assert(diff_level(&d) == DIFF_NORMAL);
}

/**
 * @brief Easy is easier than hard
 *
 * @param none
 * @return none
 */
static void test_easy(void) {
  assert(DIFF_STATS[DIFF_EASY].enemy_hp < DIFF_STATS[DIFF_HARD].enemy_hp);
  assert(DIFF_STATS[DIFF_EASY].player_hp > DIFF_STATS[DIFF_HARD].player_hp);
  assert(DIFF_STATS[DIFF_EASY].lives > DIFF_STATS[DIFF_HARD].lives);
}

/**
 * @brief Normal is the identity
 *
 * @param none
 * @return none
 */
static void test_normal(void) {
  const diff_stats_t *s = &DIFF_STATS[DIFF_NORMAL];
  assert(fabsf(s->enemy_hp - 1.0f) < EPS && fabsf(s->player_hp - 1.0f) < EPS);
  assert(s->lives == 3);
}

/**
 * @brief Hard is harder than normal
 *
 * @param none
 * @return none
 */
static void test_hard(void) {
  assert(DIFF_STATS[DIFF_HARD].enemy_damage >
         DIFF_STATS[DIFF_NORMAL].enemy_damage);
  assert(DIFF_STATS[DIFF_HARD].ammo < DIFF_STATS[DIFF_NORMAL].ammo);
}

/**
 * @brief Stats follow the selected level
 *
 * @param none
 * @return none
 */
static void test_stats(void) {
  difficulty_t d;
  diff_init(&d);
  diff_set(&d, DIFF_EASY);
  assert(diff_stats(&d) == &DIFF_STATS[DIFF_EASY]);
}

/**
 * @brief Every level has its name, and bad levels are clamped
 *
 * @param none
 * @return none
 */
static void test_name(void) {
  assert(strcmp(diff_name(DIFF_EASY), "Easy") == 0);
  assert(strcmp(diff_name(DIFF_NORMAL), "Normal") == 0);
  assert(strcmp(diff_name(DIFF_COUNT), "Hard") == 0);
}

int main(void) {
  test_init(), test_set(), test_set_low(), test_set_high(), test_name();
  test_next(), test_next_wrap(), test_next_wrap2();
  test_easy(), test_normal(), test_hard(), test_stats();
  return 0;
}
