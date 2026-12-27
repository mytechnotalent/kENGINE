/**
 * @file duel_test.c
 * @brief Tests for the duels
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

#include "duel.h"
#include "player.h"
#include <assert.h>
#include <string.h>

/**
 * @brief Whether the player sees all four corners of the enemy's field
 *
 * @param s simulation with the arena
 * @param x place of the player from west to east
 * @return true when nothing stands in between
 */
static bool sees_field(const sim_t *s, float x) {
  Vector3 eye = {x, PLAYER_EYE, DUEL_HERE.y}, a = {DUEL_MIN.x, 1, DUEL_MIN.y},
          b = {DUEL_MAX.x, 1, DUEL_MIN.y}, c = {DUEL_MIN.x, 1, DUEL_MAX.y},
          d = {DUEL_MAX.x, 1, DUEL_MAX.y};
  const level_t *l = &s->level;
  return level_sees(l, eye, a) && level_sees(l, eye, b) &&
         level_sees(l, eye, c) && level_sees(l, eye, d);
}

/**
 * @brief Nothing blocks the view during the longest sidestep
 *
 * The bot walks 45 steps to one side, which is 3.75 units.
 *
 * @param none
 * @return none
 */
static void test_free_view(void) {
  static sim_t s;
  assert(sim_load(&s, "assets/maps/level6.json", 1));
  for (int i = 0; i <= 45; ++i)
    assert(sees_field(&s, DUEL_HERE.x + (float)i * PLAYER_SPEED * SIM_DT));
}

/**
 * @brief Every enemy falls, and a harder difficulty costs at least as much
 *
 * @param kit weapons
 * @return none
 */
static void check_kit(kit_t kit) {
  for (int k = K_GRUNT; k <= K_BOSS; ++k) {
    duel_t d[3];
    for (int s = 0; s < 3; ++s)
      d[s] = duel_fight((kind_t)k, s, kit), assert(d[s].wins == DUEL_RUNS);
    assert(d[0].cost <= d[1].cost && d[1].cost <= d[2].cost);
  }
}

/**
 * @brief More health for the enemy and better weapons matter
 *
 * @param none
 * @return none
 */
static void test_order(void) {
  duel_t grunt = duel_fight(K_GRUNT, 1, KIT_PISTOL);
  duel_t boss = duel_fight(K_BOSS, 1, KIT_PISTOL);
  assert(grunt.cost > 0.0f && grunt.worst >= grunt.cost);
  assert(boss.cost > 10.0f * grunt.cost && boss.seconds > 20.0f);
  assert(duel_fight(K_BOSS, 1, KIT_ALL).seconds < boss.seconds);
}

/**
 * @brief The finding of the chapter: the hound never comes within reach
 *
 * When this fails, the hound has become dangerous. Update the chapter then.
 *
 * @param none
 * @return none
 */
static void test_hound(void) {
  duel_t d = duel_fight(K_HOUND, 2, KIT_PISTOL);
  assert(d.cost == 0.0f && d.closest > KINDS[K_HOUND].range);
}

/**
 * @brief The same duel gives the same answer
 *
 * @param none
 * @return none
 */
static void test_repeat(void) {
  duel_t a = duel_fight(K_GUNNER, 1, KIT_ALL);
  duel_fight(K_IMP, 2, KIT_PISTOL);
  duel_t b = duel_fight(K_GUNNER, 1, KIT_ALL);
  assert(a.cost == b.cost && a.seconds == b.seconds && a.hits == b.hits);
}

int main(void) {
  assert(duel_open());
  test_free_view(), check_kit(KIT_PISTOL), check_kit(KIT_ALL);
  test_order(), test_hound(), test_repeat();
  return 0;
}
