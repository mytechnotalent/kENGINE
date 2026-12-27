/**
 * @file pause_test.c
 * @brief Tests for pause and resume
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
#include <assert.h>

/**
 * @brief A fresh run is not paused
 *
 * @param none
 * @return none
 */
static void test_fresh(void) {
  gamestate_t g;
  gamestate_init(&g, DIFF_NORMAL);
  assert(!gamestate_paused(&g));
}

/**
 * @brief Pause sets the flag
 *
 * @param none
 * @return none
 */
static void test_pause(void) {
  gamestate_t g;
  gamestate_init(&g, DIFF_NORMAL);
  gamestate_pause(&g);
  assert(gamestate_paused(&g));
}

/**
 * @brief Resume clears the flag
 *
 * @param none
 * @return none
 */
static void test_resume(void) {
  gamestate_t g;
  gamestate_init(&g, DIFF_NORMAL);
  gamestate_pause(&g);
  gamestate_resume(&g);
  assert(!gamestate_paused(&g));
}

/**
 * @brief Toggle flips the flag
 *
 * @param none
 * @return none
 */
static void test_toggle(void) {
  gamestate_t g;
  gamestate_init(&g, DIFF_NORMAL);
  gamestate_toggle(&g);
  assert(gamestate_paused(&g));
  gamestate_toggle(&g);
  assert(!gamestate_paused(&g));
}

/**
 * @brief Paused update freezes enemies
 *
 * @param none
 * @return none
 */
static void test_freeze(void) {
  gamestate_t g;
  gamestate_init(&g, DIFF_NORMAL), g.player = (Vector2){400, 325};
  gamestate_pause(&g), gamestate_update(&g, 0.5f);
  assert(g.enemies[TYPE_DEMON].pos.y == 225.0f);
  gamestate_resume(&g), gamestate_update(&g, 0.5f);
  assert(g.enemies[TYPE_DEMON].pos.y > 225.0f);
}

/**
 * @brief A paused run refuses to move or fire
 *
 * @param none
 * @return none
 */
static void test_locked(void) {
  gamestate_t g;
  gamestate_init(&g, DIFF_NORMAL);
  g.player = g.enemies[0].pos;
  gamestate_pause(&g), gamestate_move(&g, (Vector2){1, 0}, 0.5f);
  assert(g.player.x == g.enemies[0].pos.x);
  assert(!gamestate_fire(&g) && g.ammo == AMMO_START);
}

/**
 * @brief Restarting works while paused and lets time run again
 *
 * @param none
 * @return none
 */
static void test_restart(void) {
  gamestate_t g;
  gamestate_init(&g, DIFF_HARD);
  g.score = 500;
  gamestate_pause(&g), gamestate_restart(&g);
  assert(!gamestate_paused(&g) && g.score == 0);
  assert(diff_level(&g.diff) == DIFF_HARD);
}

/**
 * @brief Pause survives a frame of zero time
 *
 * @param none
 * @return none
 */
static void test_zero(void) {
  gamestate_t g;
  gamestate_init(&g, DIFF_NORMAL);
  gamestate_pause(&g);
  gamestate_update(&g, 0.0f);
  assert(gamestate_paused(&g));
}

int main(void) {
  test_locked(), test_restart();
  test_fresh(), test_pause(), test_resume();
  test_toggle(), test_freeze(), test_zero();
  return 0;
}
