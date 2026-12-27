/**
 * @file content_test.c
 * @brief Tests for content table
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

#include "content.h"
#include <assert.h>
#include <string.h>

/**
 * @brief Init makes empty table
 *
 * @param none
 * @return none
 */
static void test_init(void) {
  content_table_t t;
  content_init(&t);
  assert(t.count == 0);
  assert(content_get(&t, 0) == NULL);
}

/**
 * @brief Add and find work
 *
 * @param none
 * @return none
 */
static void test_add(void) {
  content_table_t t;
  content_init(&t);
  assert(content_add(&t, "potion", CONTENT_ITEM, 25));
  assert(content_find(&t, "potion") == 0);
  assert(content_get(&t, 0)->value == 25);
}

/**
 * @brief Bad entries are rejected
 *
 * @param none
 * @return none
 */
static void test_bad(void) {
  content_table_t t;
  content_init(&t);
  assert(!content_add(&t, NULL, CONTENT_ITEM, 1));
  assert(!content_add(&t, "", CONTENT_ITEM, 1));
  assert(!content_add(&t, "x", CONTENT_ITEM, -1));
}

/**
 * @brief Kind count works
 *
 * @param none
 * @return none
 */
static void test_kind(void) {
  content_table_t t;
  content_init(&t);
  content_add(&t, "slime", CONTENT_ENEMY, 10);
  content_add(&t, "bat", CONTENT_ENEMY, 8);
  content_add(&t, "potion", CONTENT_ITEM, 25);
  assert(content_count_kind(&t, CONTENT_ENEMY) == 2);
}

/**
 * @brief Kind names are stable
 *
 * @param none
 * @return none
 */
static void test_names(void) {
  assert(strcmp(content_kind_name(CONTENT_ITEM), "item") == 0);
  assert(strcmp(content_kind_name(CONTENT_ENEMY), "enemy") == 0);
  assert(strcmp(content_kind_name(CONTENT_WEAPON), "weapon") == 0);
}

/**
 * @brief A name that does not fit is refused, never cut
 *
 * @param none
 * @return none
 */
static void test_long_name(void) {
  content_table_t t;
  content_init(&t);
  assert(!content_add(&t, "a-name-of-thirty-two-characters-", CONTENT_ITEM, 1));
  assert(content_add(&t, "a-name-of-thirty-one-characters", CONTENT_ITEM, 1));
}

/**
 * @brief The table refuses row seventeen
 *
 * @param none
 * @return none
 */
static void test_full(void) {
  content_table_t t;
  content_init(&t);
  for (int i = 0; i < CONTENT_MAX; ++i)
    assert(content_add(&t, "medkit", CONTENT_ITEM, i));
  assert(!content_add(&t, "extra", CONTENT_ITEM, 1));
}

/**
 * @brief Every kind has its own name and other numbers have none
 *
 * @param none
 * @return none
 */
static void test_kind_range(void) {
  for (int i = 0; i < CONTENT_KINDS; ++i)
    assert(strcmp(content_kind_name((content_kind_t)i), "unknown") != 0);
  assert(strcmp(content_kind_name(CONTENT_KINDS), "unknown") == 0);
}

int main(void) {
  test_init(), test_add();
  test_bad(), test_kind();
  test_names(), test_long_name();
  test_full(), test_kind_range();
  return 0;
}
