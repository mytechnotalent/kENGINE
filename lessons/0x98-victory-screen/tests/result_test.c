/**
 * @file result_test.c
 * @brief Tests for the result of a run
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

#include "gamestate.h"
#include "result.h"
#include <assert.h>
#include <string.h>

/**
 * @brief Stand on one enemy and fire until it is dead
 *
 * @param g state
 * @param i index
 * @return none
 */
static void kill_enemy(gamestate_t *g, int i) {
  g->player = g->enemies[i].pos;
  while (!typed_dead(&g->enemies[i]))
    assert(gamestate_fire(g));
}

/**
 * @brief Play a run to victory
 *
 * @param g state to fill
 * @return none
 */
static void win(gamestate_t *g) {
  gamestate_init(g, DIFF_NORMAL);
  kill_enemy(g, 0), kill_enemy(g, 1), kill_enemy(g, 2);
  g->player = g->boss.pos;
  while (!g->won)
    assert(gamestate_fire(g));
}

/**
 * @brief Make one kill, then lose every life
 *
 * @param g state to fill
 * @return none
 */
static void lose(gamestate_t *g) {
  gamestate_init(g, DIFF_NORMAL);
  kill_enemy(g, 1);
  while (!gamestate_over(g))
    g->health.hp = 0.0f, gamestate_update(g, 0.0f);
}

/**
 * @brief A real victory gives its title, score and lives
 *
 * @param none
 * @return none
 */
static void test_win(void) {
  gamestate_t g;
  win(&g);
  result_t r = result_from(&g);
  assert(result_won(r) && result_score(r) == 800 && r.lives == 3);
  assert(strcmp(result_title(r), "Victory") == 0);
}

/**
 * @brief A real defeat keeps the points and shows zero lives
 *
 * @param none
 * @return none
 */
static void test_loss(void) {
  gamestate_t g;
  lose(&g);
  result_t r = result_from(&g);
  assert(!result_won(r) && result_score(r) == 100 && r.lives == 0);
  assert(strcmp(result_title(r), "Defeat") == 0);
}

/**
 * @brief The result is a copy: restarting the run does not change it
 *
 * @param none
 * @return none
 */
static void test_snapshot(void) {
  gamestate_t g;
  win(&g);
  result_t r = result_from(&g);
  gamestate_restart(&g);
  assert(g.score == 0 && result_score(r) == 800 && result_won(r));
}

int main(void) {
  test_win(), test_loss(), test_snapshot();
  return 0;
}
