/**
 * @file binds_test.c
 * @brief Tests for the keys of the player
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

#include "binds.h"
#include "rng.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

// File used by the tests.
#define PATH "build/keys.cfg"
// A file that gives forward and back the same key.
#define TWICE                                                                  \
  "forward 87\nback 87\nleft 65\nright 68\nturnleft 263\n"                     \
  "turnright 262\nfire 341\nuse 69\n"

/**
 * @brief Write a file with the given text and try to load it
 *
 * @param b keys
 * @param text content
 * @return what binds_load returned
 */
static bool load(binds_t *b, const char *text) {
  FILE *f = fopen(PATH, "w");
  assert(f != NULL && fputs(text, f) >= 0);
  assert(fclose(f) == 0);
  return binds_load(b, PATH);
}

/**
 * @brief Whether every action has a key that no other action has
 *
 * @param b keys
 * @return true when complete
 */
static bool all_different(const binds_t *b) {
  for (int i = 0; i < ACT_COUNT; ++i)
    for (int j = 0; j < i; ++j)
      if (b->key[i] == b->key[j])
        return false;
  return true;
}

/**
 * @brief Taking a used key swaps once, a free key and the own key do not
 *
 * @param none
 * @return none
 */
static void test_swap(void) {
  binds_t b;
  binds_reset(&b), binds_set(&b, ACT_USE, KEY_W);
  binds_set(&b, ACT_USE, KEY_W);
  assert(b.key[ACT_USE] == KEY_W && b.key[ACT_FORWARD] == KEY_E);
  binds_set(&b, ACT_FIRE, KEY_F);
  assert(b.key[ACT_FIRE] == KEY_F && all_different(&b));
}

/**
 * @brief Give a random action one of twelve keys
 *
 * @param b keys
 * @param r random generator
 * @return none
 */
static void change_one(binds_t *b, rng_t *r) {
  int key = rng_range(r, KEY_A, KEY_A + 11);
  binds_set(b, (action_t)rng_range(r, 0, ACT_COUNT - 1), key);
}

/**
 * @brief Ten thousand random changes never leave two actions on one key
 *
 * @param none
 * @return none
 */
static void test_random(void) {
  binds_t b;
  rng_t r;
  rng_seed(&r, 7), binds_reset(&b);
  for (int i = 0; i < 10000; ++i)
    change_one(&b, &r), assert(all_different(&b));
}

/**
 * @brief The file brings every key back
 *
 * @param none
 * @return none
 */
static void test_file(void) {
  binds_t b, back;
  binds_reset(&b), binds_reset(&back);
  binds_set(&b, ACT_LEFT, KEY_J), binds_set(&b, ACT_USE, KEY_W);
  assert(binds_save(&b, PATH) && binds_load(&back, PATH));
  assert(memcmp(&b, &back, sizeof(b)) == 0);
}

/**
 * @brief Refused files leave the keys alone
 *
 * @param none
 * @return none
 */
static void test_refused(void) {
  binds_t b, start;
  binds_reset(&b), binds_reset(&start);
  assert(!binds_load(&b, "build/none.cfg") && !load(&b, ""));
  assert(!load(&b, "forward 87\nback 83\n") && !load(&b, TWICE));
  assert(memcmp(&b, &start, sizeof(b)) == 0);
}

/**
 * @brief Names for letters, special keys and unknown keys
 *
 * @param none
 * @return none
 */
static void test_names(void) {
  assert(strcmp(binds_key(KEY_W), "W") == 0);
  assert(strcmp(binds_key(KEY_LEFT_CONTROL), "Left Ctrl") == 0);
  assert(strcmp(binds_key(KEY_F5), "?") == 0);
  assert(strcmp(binds_action(ACT_TURN_L), "turnleft") == 0);
}

int main(void) {
  test_swap(), test_random(), test_file(), test_refused(), test_names();
  printf("binds: swap, 10000 random changes, file, refused files: ok\n");
  return 0;
}
