/**
 * @file validate_test.c
 * @brief Tests for content validation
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
#include "validate.h"
#include <assert.h>
#include <string.h>

/**
 * @brief A good table passes
 *
 * @param none
 * @return none
 */
static void test_good(void) {
  content_table_t t;
  content_init(&t);
  content_add(&t, "potion", CONTENT_ITEM, 25);
  content_add(&t, "slime", CONTENT_ENEMY, 10);
  validate_result_t r = content_validate(&t);
  assert(r.ok && strcmp(r.error, "ok") == 0);
}

/**
 * @brief Empty table fails
 *
 * @param none
 * @return none
 */
static void test_empty(void) {
  content_table_t t;
  content_init(&t);
  validate_result_t r = content_validate(&t);
  assert(!r.ok && strcmp(r.error, "empty table") == 0);
}

/**
 * @brief Duplicate name fails
 *
 * @param none
 * @return none
 */
static void test_duplicate(void) {
  content_table_t t;
  content_init(&t);
  content_add(&t, "potion", CONTENT_ITEM, 25);
  content_add(&t, "potion", CONTENT_ITEM, 25);
  validate_result_t r = content_validate(&t);
  assert(!r.ok && r.bad_index == 1);
}

/**
 * @brief Missing name fails
 *
 * @param none
 * @return none
 */
static void test_missing_name(void) {
  content_table_t t;
  content_init(&t);
  content_add(&t, "potion", CONTENT_ITEM, 25);
  t.entries[0].name[0] = '\0';
  validate_result_t r = content_validate(&t);
  assert(!r.ok && strcmp(r.error, "missing name") == 0);
}

/**
 * @brief Negative value fails
 *
 * @param none
 * @return none
 */
static void test_negative(void) {
  content_table_t t;
  content_init(&t);
  content_add(&t, "potion", CONTENT_ITEM, 25);
  t.entries[0].value = -1;
  validate_result_t r = content_validate(&t);
  assert(!r.ok && strcmp(r.error, "negative value") == 0);
}

/**
 * @brief With two problems the first one is reported
 *
 * @param none
 * @return none
 */
static void test_first_problem(void) {
  content_table_t t = {.count = 3};
  strcpy(t.entries[0].name, "medkit");
  strcpy(t.entries[1].name, "medkit");
  t.entries[2].value = -1;
  validate_result_t r = content_validate(&t);
  assert(r.bad_index == 1 && strcmp(r.error, "duplicate name") == 0);
}

int main(void) {
  test_good(), test_empty();
  test_duplicate(), test_missing_name();
  test_negative(), test_first_problem();
  return 0;
}
