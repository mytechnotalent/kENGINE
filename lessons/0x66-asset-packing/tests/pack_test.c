/**
 * @file pack_test.c
 * @brief Tests for the asset pack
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

#include "pack.h"
#include <assert.h>
#include <limits.h>
#include <stddef.h>
#include <string.h>

/**
 * @brief A new pack is empty
 *
 * @param none
 * @return none
 */
static void test_init(void) {
  pack_t p;
  pack_init(&p);
  assert(p.count == 0 && pack_used(&p) == 0);
}

/**
 * @brief Added bytes come back unchanged by name
 *
 * @param none
 * @return none
 */
static void test_roundtrip(void) {
  pack_t p = {0};
  int values[3] = {7, 8, 9};
  assert(pack_add(&p, "nums", values, (int)sizeof values) == 0);
  int size = 0;
  const int *got = pack_get(&p, "nums", &size);
  assert(got[0] == 7 && got[2] == 9 && size == (int)sizeof values);
}

/**
 * @brief Missing names return NULL and leave the size alone
 *
 * @param none
 * @return none
 */
static void test_missing(void) {
  pack_t p;
  pack_init(&p);
  int size = 123;
  assert(pack_get(&p, "nope", &size) == NULL);
  assert(size == 123);
}

/**
 * @brief The first of two equal names wins
 *
 * @param none
 * @return none
 */
static void test_duplicate(void) {
  pack_t p = {0};
  pack_add(&p, "x", "one", 3);
  pack_add(&p, "x", "two", 3);
  int size;
  const char *s = pack_get(&p, "x", &size);
  assert(size == 3 && memcmp(s, "one", 3) == 0);
}

/**
 * @brief Bad names and oversized assets are refused
 *
 * @param none
 * @return none
 */
static void test_limits(void) {
  pack_t p;
  pack_init(&p);
  assert(pack_add(&p, "this_name_is_too_long", "x", 1) == -1);
  assert(pack_add(&p, NULL, "x", 1) == -1);
  assert(pack_add(&p, "big", "x", PACK_BYTES + 1) == -1);
  assert(pack_add(&p, "neg", "x", -1) == -1);
}

/**
 * @brief The entry table stops at capacity
 *
 * @param none
 * @return none
 */
static void test_entries(void) {
  pack_t p;
  pack_init(&p);
  for (int i = 0; i < PACK_MAX; ++i)
    assert(pack_add(&p, "a", "x", 1) >= 0);
  assert(pack_add(&p, "b", "x", 1) == -1);
}

/**
 * @brief The blob stops at its capacity
 *
 * @param none
 * @return none
 */
static void test_bytes(void) {
  static const char whole[PACK_BYTES];
  pack_t p;
  pack_init(&p);
  assert(pack_add(&p, "whole", whole, PACK_BYTES) >= 0);
  assert(pack_add(&p, "more", "x", 1) == -1);
  assert(pack_used(&p) == PACK_BYTES);
}

/**
 * @brief A size near the int limit is refused in a pack that is not empty
 *
 * @param none
 * @return none
 */
static void test_huge(void) {
  pack_t p;
  pack_init(&p);
  assert(pack_add(&p, "small", "xy", 2) == 0);
  assert(pack_add(&p, "huge", "x", INT_MAX) == -1);
  assert(p.count == 1 && pack_used(&p) == 2);
}

int main(void) {
  test_init(), test_roundtrip();
  test_missing(), test_duplicate();
  test_limits(), test_entries(), test_bytes();
  test_huge();
  return 0;
}
