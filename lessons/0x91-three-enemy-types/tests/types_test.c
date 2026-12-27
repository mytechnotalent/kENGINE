/**
 * @file types_test.c
 * @brief Tests for the three enemy types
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

#include "types.h"
#include <assert.h>
#include <math.h>

// Tolerance for float comparisons.
#define EPS 0.001f

/**
 * @brief Init copies the stats for a kind
 *
 * @param none
 * @return none
 */
static void test_init(void) {
  typed_t t;
  typed_init(&t, TYPE_IMP, (Vector2){10, 20});
  assert(t.kind == TYPE_IMP && t.hp == TYPE_STATS[TYPE_IMP].hp);
  assert(t.pos.x == 10.0f && t.alive);
}

/**
 * @brief The three kinds differ in health
 *
 * @param none
 * @return none
 */
static void test_kinds(void) {
  typed_t a, b, c;
  typed_init(&a, TYPE_GRUNT, (Vector2){0, 0});
  typed_init(&b, TYPE_IMP, (Vector2){0, 0});
  typed_init(&c, TYPE_DEMON, (Vector2){0, 0});
  assert(a.stats.hp < c.stats.hp && b.stats.speed > a.stats.speed);
  assert(a.stats.damage < c.stats.damage);
}

/**
 * @brief A grunt chases a visible player
 *
 * @param none
 * @return none
 */
static void test_chase(void) {
  typed_t t;
  typed_init(&t, TYPE_GRUNT, (Vector2){0, 0});
  typed_update(&t, (Vector2){50, 0}, 0.1f);
  assert(t.pos.x > 0.0f);
}

/**
 * @brief An imp has a long range and a fast cooldown
 *
 * @param none
 * @return none
 */
static void test_imp(void) {
  typed_t t;
  typed_init(&t, TYPE_IMP, (Vector2){0, 0});
  assert(t.stats.range > 100.0f && t.stats.cooldown < 0.5f);
}

/**
 * @brief A demon is slow and tough
 *
 * @param none
 * @return none
 */
static void test_demon(void) {
  typed_t t;
  typed_init(&t, TYPE_DEMON, (Vector2){0, 0});
  assert(t.stats.hp > 100.0f && t.stats.speed < 80.0f);
}

/**
 * @brief Damage reduces health and kills at zero
 *
 * @param none
 * @return none
 */
static void test_hurt(void) {
  typed_t t;
  typed_init(&t, TYPE_GRUNT, (Vector2){0, 0});
  typed_hurt(&t, 1000.0f);
  assert(typed_dead(&t) && t.hp == 0.0f);
}

/**
 * @brief A dead enemy does not move
 *
 * @param none
 * @return none
 */
static void test_dead(void) {
  typed_t t;
  typed_init(&t, TYPE_GRUNT, (Vector2){0, 0});
  typed_hurt(&t, 1000.0f);
  Vector2 p = t.pos;
  typed_update(&t, (Vector2){50, 0}, 0.1f);
  assert(t.pos.x == p.x && t.pos.y == p.y);
}

/**
 * @brief An attack sets the cooldown
 *
 * @param none
 * @return none
 */
static void test_cooldown(void) {
  typed_t t;
  typed_init(&t, TYPE_GRUNT, (Vector2){0, 0});
  typed_update(&t, (Vector2){10, 0}, 0.1f);
  assert(t.timer > 0.0f);
}

/**
 * @brief Total damage of ten seconds in range
 *
 * @param kind enemy kind
 * @return damage
 */
static float ten_seconds(type_kind_t kind) {
  typed_t t;
  float sum = 0.0f;
  typed_init(&t, kind, (Vector2){0, 0});
  for (int i = 0; i < 600; ++i)
    sum += typed_update(&t, (Vector2){10, 0}, 1.0f / 60.0f);
  return sum;
}

/**
 * @brief Every kind keeps attacking at its own rhythm
 *
 * @param none
 * @return none
 */
static void test_repeats(void) {
  float imp = ten_seconds(TYPE_IMP) / TYPE_STATS[TYPE_IMP].damage;
  float grunt = ten_seconds(TYPE_GRUNT) / TYPE_STATS[TYPE_GRUNT].damage;
  assert(imp >= 23.0f && imp <= 25.0f);
  assert(grunt >= 9.0f && grunt <= 10.0f);
}

/**
 * @brief The first attack waits one cooldown
 *
 * @param none
 * @return none
 */
static void test_first_wait(void) {
  typed_t t;
  typed_init(&t, TYPE_GRUNT, (Vector2){0, 0});
  assert(typed_update(&t, (Vector2){10, 0}, 0.5f) == 0.0f);
  assert(typed_update(&t, (Vector2){10, 0}, 0.6f) == 8.0f);
}

/**
 * @brief A long step stops at the player
 *
 * @param none
 * @return none
 */
static void test_no_overshoot(void) {
  typed_t t;
  typed_init(&t, TYPE_GRUNT, (Vector2){0, 0});
  typed_update(&t, (Vector2){40, 0}, 5.0f);
  assert(fabsf(t.pos.x - 40.0f) < EPS);
}

int main(void) {
  test_init(), test_kinds();
  test_chase(), test_imp();
  test_demon(), test_hurt();
  test_dead(), test_cooldown();
  test_repeats(), test_first_wait(), test_no_overshoot();
  return 0;
}
