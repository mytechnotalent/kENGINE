/**
 * @file hmap_test.c
 * @brief Tests for the string-to-int hash map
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
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS
 * IN THE SOFTWARE.
 */

#include "hmap.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

/**
 * @brief A new map is empty
 *
 * @param none
 * @return none
 */
static void test_init(void) {
  hmap_t m;
  hmap_init(&m);
  assert(m.entries == NULL && m.count == 0 && m.capacity == 0);
  hmap_free(&m);
}

/**
 * @brief A stored key can be read back
 *
 * @param none
 * @return none
 */
static void test_set_get(void) {
  hmap_t m;
  hmap_init(&m);
  assert(hmap_set(&m, "gold", 42));
  assert(hmap_has(&m, "gold"));
  assert(hmap_get(&m, "gold") == 42);
  hmap_free(&m);
}

/**
 * @brief Overwriting a key does not add a second entry
 *
 * @param none
 * @return none
 */
static void test_overwrite(void) {
  hmap_t m;
  hmap_init(&m);
  hmap_set(&m, "hp", 10);
  hmap_set(&m, "hp", 20);
  assert(hmap_get(&m, "hp") == 20 && m.count == 1);
  hmap_free(&m);
}

/**
 * @brief Store n numbered keys
 *
 * @param m map
 * @param n number of keys
 * @return none
 */
static void fill(hmap_t *m, int n) {
  char key[HMAP_KEY];
  for (int i = 0; i < n; ++i) {
    snprintf(key, sizeof(key), "k%d", i);
    assert(hmap_set(m, key, i));
  }
}

/**
 * @brief Assert that n numbered keys hold their numbers
 *
 * @param m map
 * @param n number of keys
 * @return none
 */
static void check(const hmap_t *m, int n) {
  char key[HMAP_KEY];
  for (int i = 0; i < n; ++i) {
    snprintf(key, sizeof(key), "k%d", i);
    assert(hmap_has(m, key) && hmap_get(m, key) == i);
  }
}

/**
 * @brief Growth keeps every key reachable
 *
 * @param none
 * @return none
 */
static void test_growth(void) {
  hmap_t m;
  hmap_init(&m);
  fill(&m, 200);
  assert(m.count == 200 && m.capacity >= 200);
  check(&m, 200);
  hmap_free(&m);
}

/**
 * @brief Missing keys are safe on an empty map
 *
 * @param none
 * @return none
 */
static void test_missing(void) {
  hmap_t m;
  hmap_init(&m);
  assert(!hmap_has(&m, "nope"));
  assert(hmap_get(&m, "nope") == 0);
  hmap_free(&m);
}

/**
 * @brief Keys that do not fit are refused
 *
 * @param none
 * @return none
 */
static void test_long_key(void) {
  hmap_t m;
  hmap_init(&m);
  char key[HMAP_KEY + 1] = {0};
  memset(key, 'a', HMAP_KEY);
  assert(!hmap_set(&m, key, 1));
  hmap_free(&m);
}

/**
 * @brief Clear empties the map but keeps the slots
 *
 * @param none
 * @return none
 */
static void test_clear(void) {
  hmap_t m;
  hmap_init(&m);
  hmap_set(&m, "a", 1);
  hmap_clear(&m);
  assert(!hmap_has(&m, "a") && m.count == 0 && m.capacity > 0);
  hmap_free(&m);
}

/**
 * @brief The empty key marks a free slot, so it is refused
 *
 * @param none
 * @return none
 */
static void test_empty_key(void) {
  hmap_t m;
  hmap_init(&m);
  hmap_set(&m, "a", 1);
  assert(!hmap_set(&m, "", 5) && !hmap_has(&m, ""));
  assert(m.count == 1);
  hmap_free(&m);
}

int main(void) {
  test_init(), test_set_get(), test_overwrite();
  test_growth(), test_missing(), test_long_key(), test_clear();
  test_empty_key();
  return 0;
}
