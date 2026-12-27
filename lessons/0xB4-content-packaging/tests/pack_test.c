/**
 * @file pack_test.c
 * @brief Tests for content packaging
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

#include "pack.h"
#include <assert.h>
#include <string.h>

/**
 * @brief Init makes empty package
 *
 * @param none
 * @return none
 */
static void test_init(void) {
  pack_t p;
  pack_init(&p);
  assert(p.count == 0);
  assert(pack_get(&p, 0) == NULL);
}

/**
 * @brief Add and find work
 *
 * @param none
 * @return none
 */
static void test_add(void) {
  pack_t p;
  const char *data = "hello";
  pack_init(&p);
  assert(pack_add(&p, "a.txt", data, 5));
  assert(pack_find(&p, "a.txt") == 0);
  assert(pack_get(&p, 0)->size == 5);
}

/**
 * @brief Bad inputs are rejected
 *
 * @param none
 * @return none
 */
static void test_bad(void) {
  pack_t p;
  const char *data = "x";
  pack_init(&p);
  assert(!pack_add(&p, NULL, data, 1));
  assert(!pack_add(&p, "", data, 1));
  assert(!pack_add(&p, "a", NULL, 1));
}

/**
 * @brief Data larger than the whole package is refused
 *
 * @param none
 * @return none
 */
static void test_size(void) {
  static pack_t p;
  static uint8_t data[PACK_BYTES + 1];
  pack_init(&p);
  assert(!pack_add(&p, "big", data, PACK_BYTES + 1) && p.count == 0);
  assert(pack_add(&p, "fits", data, PACK_BYTES));
}

/**
 * @brief Missing name returns -1
 *
 * @param none
 * @return none
 */
static void test_missing(void) {
  pack_t p;
  pack_init(&p);
  assert(pack_find(&p, "nope") == -1);
}

/**
 * @brief Entries lie back to back and keep their own bytes
 *
 * @param none
 * @return none
 */
static void test_offsets(void) {
  static pack_t p;
  pack_init(&p);
  assert(pack_add(&p, "a", "hello", 5) && pack_add(&p, "b", "world!", 6));
  const pack_entry_t *b = pack_get(&p, 1);
  assert(b->offset == 5 && b->size == 6 && p.used == 11);
  assert(memcmp(pack_data(&p, b), "world!", 6) == 0);
}

/**
 * @brief A second entry with the same name is refused
 *
 * @param none
 * @return none
 */
static void test_same_name(void) {
  static pack_t p;
  pack_init(&p);
  assert(pack_add(&p, "a", "1", 1));
  assert(!pack_add(&p, "a", "2", 1) && p.count == 1);
}

/**
 * @brief A name that does not fit is refused, never cut
 *
 * @param none
 * @return none
 */
static void test_long_name(void) {
  static pack_t p;
  pack_init(&p);
  assert(!pack_add(&p, "a-name-of-thirty-two-characters-", "1", 1));
}

/**
 * @brief Entry seventeen is refused
 *
 * @param none
 * @return none
 */
static void test_full(void) {
  static pack_t p;
  char name[2] = "a";
  pack_init(&p);
  for (int i = 0; i < PACK_MAX; ++i, ++name[0])
    assert(pack_add(&p, name, "1", 1));
  assert(!pack_add(&p, "extra", "1", 1));
}

int main(void) {
  test_init(), test_add();
  test_bad(), test_size();
  test_missing(), test_offsets();
  test_same_name(), test_long_name();
  test_full();
  return 0;
}
