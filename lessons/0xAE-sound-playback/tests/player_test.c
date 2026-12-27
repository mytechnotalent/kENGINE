/**
 * @file player_test.c
 * @brief Tests for sound playback requests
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

#include "loader.h"
#include "player.h"
#include "soundfx.h"
#include "bank.h"
#include <assert.h>

/**
 * @brief Build manifest, loader and player
 *
 * @param m manifest
 * @param l loader
 * @param p player
 * @return none
 */
static void setup(sfx_manifest_t *m, sfx_loader_t *l, sfx_player_t *p) {
  sfx_init(m);
  sfx_add(m, "shot", "assets/sfx/shot.ogg");
  sfx_add(m, "hit", "assets/sfx/hit.ogg");
  loader_init(l, m);
  loader_mark_loaded(l, 0);
  player_init(p, m);
}

/**
 * @brief Loaded slot can play
 *
 * @param none
 * @return none
 */
static void test_play(void) {
  sfx_manifest_t m;
  sfx_loader_t l;
  sfx_player_t p;
  setup(&m, &l, &p);
  assert(player_play(&p, &m, &l, "shot"));
  assert(player_plays(&p, 0) == 1);
}

/**
 * @brief Unloaded slot is rejected
 *
 * @param none
 * @return none
 */
static void test_unloaded(void) {
  sfx_manifest_t m;
  sfx_loader_t l;
  sfx_player_t p;
  setup(&m, &l, &p);
  assert(!player_play(&p, &m, &l, "hit"));
  assert(player_plays(&p, 1) == 0);
}

/**
 * @brief Missing name is rejected
 *
 * @param none
 * @return none
 */
static void test_missing(void) {
  sfx_manifest_t m;
  sfx_loader_t l;
  sfx_player_t p;
  setup(&m, &l, &p);
  assert(!player_play(&p, &m, &l, "nope"));
}

/**
 * @brief Total counts accepted plays
 *
 * @param none
 * @return none
 */
static void test_total(void) {
  sfx_manifest_t m;
  sfx_loader_t l;
  sfx_player_t p;
  setup(&m, &l, &p);
  player_play(&p, &m, &l, "shot");
  assert(player_play(&p, &m, &l, "shot") && player_total(&p) == 2);
}

// Sound data of the decoding test.
static sfx_bank_t bank;

/**
 * @brief The gate follows what was really decoded
 *
 * @param none
 * @return none
 */
static void test_decoded(void) {
  sfx_manifest_t m;
  sfx_loader_t l;
  sfx_player_t p;
  setup(&m, &l, &p);
  bank_decode(&bank, &m, &l), bank_unload(&bank);
  assert(player_play(&p, &m, &l, "hit") && player_plays(&p, 1) == 1);
}

int main(void) {
  test_play(), test_unloaded();
  test_missing(), test_total();
  test_decoded();
  return 0;
}
