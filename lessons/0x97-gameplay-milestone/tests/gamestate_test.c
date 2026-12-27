/**
 * @file gamestate_test.c
 * @brief Tests for one run of the game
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
#include <math.h>

/**
 * @brief Whether two floats are within a small tolerance
 *
 * @param a first
 * @param b second
 * @return true when close
 */
static bool near(float a, float b) { return fabsf(a - b) < 0.01f; }

/**
 * @brief Start a run on a level
 *
 * @param level difficulty
 * @return state
 */
static gamestate_t start(diff_t level) {
  gamestate_t g;
  gamestate_init(&g, level);
  return g;
}

/**
 * @brief Stand on an enemy and shoot until it is dead
 *
 * @param g state
 * @param i index
 * @return shells spent
 */
static int kill_enemy(gamestate_t *g, int i) {
  int shells = 0;
  g->player = g->enemies[i].pos;
  while (!typed_dead(&g->enemies[i]) && gamestate_fire(g))
    ++shells;
  return shells;
}

/**
 * @brief Clear the enemies, then shoot the boss until the run is won
 *
 * @param g state
 * @return shells spent
 */
static int clear_run(gamestate_t *g) {
  for (int i = 0; i < ENEMIES; ++i)
    kill_enemy(g, i);
  g->player = g->boss.pos;
  while (gamestate_fire(g))
    assert(g->boss_awake);
  return AMMO_START - g->ammo;
}

/**
 * @brief A fresh run on normal
 *
 * @param none
 * @return none
 */
static void test_init(void) {
  gamestate_t g = start(DIFF_NORMAL);
  assert(g.health.hp == 100.0f && g.health.armor == 50.0f);
  assert(g.ammo == AMMO_START && g.score == 0 && life_count(&g.life) == 3);
  assert(!gamestate_over(&g) && !g.boss_awake);
}

/**
 * @brief The difficulty scales health, speed, damage and lives
 *
 * @param none
 * @return none
 */
static void test_difficulty(void) {
  gamestate_t easy = start(DIFF_EASY), hard = start(DIFF_HARD);
  assert(near(easy.enemies[TYPE_GRUNT].hp, 48.0f));
  assert(near(hard.enemies[TYPE_GRUNT].hp, 112.0f));
  assert(near(hard.enemies[TYPE_IMP].stats.speed, 143.0f));
  assert(near(hard.enemies[TYPE_DEMON].stats.damage, 22.5f));
}

/**
 * @brief The boss and the life counter follow the difficulty too
 *
 * @param none
 * @return none
 */
static void test_difficulty_boss(void) {
  gamestate_t easy = start(DIFF_EASY), hard = start(DIFF_HARD);
  assert(near(hard.boss.hp, 280.0f) && near(easy.boss.hp, 120.0f));
  assert(life_count(&easy.life) == 5 && life_count(&hard.life) == 2);
}

/**
 * @brief No shells, or nothing in reach, spends nothing
 *
 * @param none
 * @return none
 */
static void test_fire_refused(void) {
  gamestate_t g = start(DIFF_NORMAL);
  assert(!gamestate_fire(&g) && g.ammo == AMMO_START);
  g.player = g.enemies[0].pos, g.ammo = 0;
  assert(!gamestate_fire(&g) && g.ammo == 0);
}

/**
 * @brief The nearest enemy takes the hit
 *
 * @param none
 * @return none
 */
static void test_fire_hits(void) {
  gamestate_t g = start(DIFF_NORMAL);
  g.player = g.enemies[TYPE_GRUNT].pos;
  assert(gamestate_fire(&g) && g.ammo == AMMO_START - 1);
  assert(near(g.enemies[TYPE_GRUNT].hp, 55.0f));
  assert(near(g.enemies[TYPE_IMP].hp, 30.0f));
}

/**
 * @brief A sleeping boss cannot be shot, even from on top of it
 *
 * @param none
 * @return none
 */
static void test_boss_sleeps(void) {
  gamestate_t g = start(DIFF_NORMAL);
  g.enemies[0].pos = g.enemies[1].pos = (Vector2){0, 0};
  g.player = g.boss.pos;
  assert(!gamestate_fire(&g) && g.ammo == AMMO_START);
}

/**
 * @brief The boss wakes only after the third kill
 *
 * @param none
 * @return none
 */
static void test_boss_wakes(void) {
  gamestate_t g = start(DIFF_NORMAL);
  kill_enemy(&g, 0), kill_enemy(&g, 1);
  assert(!g.boss_awake && g.score == 200);
  kill_enemy(&g, 2);
  assert(g.boss_awake && g.score == 300 && !g.won);
}

/**
 * @brief Killing the boss wins, and the starting shells are enough on every
 * level
 *
 * @param none
 * @return none
 */
static void test_win(void) {
  static const int SHELLS[DIFF_COUNT] = {12, 20, 28};
  for (int level = 0; level < DIFF_COUNT; ++level) {
    gamestate_t g = start((diff_t)level);
    assert(clear_run(&g) == SHELLS[level]);
    assert(g.won && gamestate_over(&g) && g.score == 800);
  }
}

/**
 * @brief Armor takes half of each hit until it is gone
 *
 * @param none
 * @return none
 */
static void test_armor_absorbs(void) {
  gamestate_t g = start(DIFF_NORMAL);
  g.player = g.enemies[TYPE_DEMON].pos;
  for (int i = 0; i < 60; ++i)
    gamestate_update(&g, 1.0f / 60.0f);
  assert(near(g.health.hp, 93.75f) && near(g.health.armor, 43.75f));
}

/**
 * @brief Stand on a pickup for two frames
 *
 * @param g state
 * @param i pickup index
 * @return none
 */
static void touch(gamestate_t *g, int i) {
  g->player = g->items[i];
  gamestate_update(g, 0.0f), gamestate_update(g, 0.0f);
  assert(g->item_taken[i]);
}

/**
 * @brief The three pickups give what they promise, once
 *
 * @param none
 * @return none
 */
static void test_pickups(void) {
  gamestate_t g = start(DIFF_NORMAL);
  g.health.hp = 50.0f;
  touch(&g, 0), touch(&g, 1), touch(&g, 2);
  assert(g.health.hp == 70.0f && g.health.armor == 75.0f && g.ammo == 46);
}

/**
 * @brief Shells from pickups follow the difficulty and stop at the cap
 *
 * @param none
 * @return none
 */
static void test_ammo_scale(void) {
  gamestate_t g = start(DIFF_HARD);
  touch(&g, 2);
  assert(g.ammo == AMMO_START + 8);
  g.ammo = AMMO_MAX - 1;
  touch(&g, 0);
  assert(g.ammo == AMMO_MAX);
}

/**
 * @brief A death costs a life but keeps score, shells and kills
 *
 * @param none
 * @return none
 */
static void test_death_keeps_progress(void) {
  gamestate_t g = start(DIFF_NORMAL);
  int spent = kill_enemy(&g, 0);
  g.health.hp = 0.0f, gamestate_update(&g, 0.0f);
  assert(life_count(&g.life) == 2 && g.health.hp == 100.0f);
  assert(g.score == 100 && g.ammo == AMMO_START - spent);
  assert(typed_dead(&g.enemies[0]) && !gamestate_over(&g));
}

/**
 * @brief Three deaths end the run, and a lost run refuses shots
 *
 * @param none
 * @return none
 */
static void test_lost(void) {
  gamestate_t g = start(DIFF_NORMAL);
  for (int i = 0; i < 3; ++i)
    g.health.hp = 0.0f, gamestate_update(&g, 0.0f);
  assert(gamestate_over(&g) && !g.won);
  g.player = g.enemies[0].pos;
  assert(!gamestate_fire(&g) && g.score == 0 && g.ammo == AMMO_START);
}

/**
 * @brief Walking stops at the arena edges and a diagonal is not faster
 *
 * @param none
 * @return none
 */
static void test_move(void) {
  gamestate_t g = start(DIFF_NORMAL);
  gamestate_move(&g, (Vector2){1, 1}, 0.5f);
  assert(near(g.player.x, 170.71f) && near(g.player.y, 295.71f));
  gamestate_move(&g, (Vector2){-1, 0}, 100.0f);
  gamestate_move(&g, (Vector2){0, 1}, 100.0f);
  assert(g.player.x == 0.0f && g.player.y == WORLD_H);
}

/**
 * @brief Restart rebuilds the run at the same difficulty
 *
 * @param none
 * @return none
 */
static void test_restart(void) {
  gamestate_t g = start(DIFF_HARD);
  clear_run(&g);
  gamestate_restart(&g);
  assert(g.score == 0 && g.ammo == AMMO_START && !g.won && !g.boss_awake);
  assert(diff_level(&g.diff) == DIFF_HARD && life_count(&g.life) == 2);
}

int main(void) {
  test_init(), test_difficulty(), test_difficulty_boss(), test_move();
  test_fire_refused(), test_fire_hits(), test_boss_sleeps(), test_boss_wakes();
  test_win(), test_lost(), test_death_keeps_progress(), test_restart();
  test_armor_absorbs(), test_pickups(), test_ammo_scale();
  return 0;
}
