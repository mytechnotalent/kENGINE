/**
 * @file audio_meta_test.c
 * @brief Tests for sound and metadata milestone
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

#include "audio_meta.h"
#include <assert.h>
#include <string.h>

/**
 * @brief Init builds valid metadata and manifest
 *
 * @param none
 * @return none
 */
static void test_init(void) {
  audio_meta_t a;
  audio_meta_init(&a);
  assert(meta_valid(&a.meta));
  assert(a.sfx.count == 4);
  assert(!audio_meta_ready(&a));
}

/**
 * @brief Loading all makes it ready
 *
 * @param none
 * @return none
 */
static void test_load(void) {
  audio_meta_t a;
  audio_meta_init(&a);
  assert(audio_meta_load_all(&a, "assets/maps/dungeon.json"));
  assert(audio_meta_ready(&a));
  audio_meta_unload(&a);
}

/**
 * @brief Play works after load
 *
 * @param none
 * @return none
 */
static void test_play(void) {
  audio_meta_t a;
  audio_meta_init(&a);
  assert(audio_meta_load_all(&a, "assets/maps/dungeon.json"));
  assert(audio_meta_play(&a, "shot"));
  assert(player_total(&a.player) == 1);
  audio_meta_unload(&a);
}

/**
 * @brief Missing name is rejected
 *
 * @param none
 * @return none
 */
static void test_missing(void) {
  audio_meta_t a;
  audio_meta_init(&a);
  assert(audio_meta_load_all(&a, "assets/maps/dungeon.json"));
  assert(!audio_meta_play(&a, "nope"));
  audio_meta_unload(&a);
}

/**
 * @brief Metadata name is set
 *
 * @param none
 * @return none
 */
static void test_meta(void) {
  audio_meta_t a;
  audio_meta_init(&a);
  assert(audio_meta_load_all(&a, "assets/maps/dungeon.json"));
  assert(strcmp(a.meta.name, "The Dungeon") == 0);
  audio_meta_unload(&a);
}

/**
 * @brief A missing map file means not everything loaded
 *
 * @param none
 * @return none
 */
static void test_no_map(void) {
  audio_meta_t a;
  audio_meta_init(&a);
  assert(!audio_meta_load_all(&a, "assets/maps/missing.json"));
  assert(!audio_meta_ready(&a) && loader_ready(&a.loader));
  audio_meta_unload(&a);
}

/**
 * @brief A sound file that is gone keeps the milestone from being ready
 *
 * @param none
 * @return none
 */
static void test_no_sound(void) {
  audio_meta_t a;
  audio_meta_init(&a);
  sfx_add(&a.sfx, "ghost", "assets/sfx/ghost.ogg");
  assert(!audio_meta_load_all(&a, "assets/maps/dungeon.json"));
  assert(!audio_meta_ready(&a) && !audio_meta_play(&a, "ghost"));
  audio_meta_unload(&a);
}

int main(void) {
  test_init(), test_load();
  test_play(), test_missing();
  test_meta(), test_no_map();
  test_no_sound();
  return 0;
}
