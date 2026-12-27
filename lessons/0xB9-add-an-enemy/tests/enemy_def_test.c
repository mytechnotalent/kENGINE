/**
 * @file enemy_def_test.c
 * @brief Tests for enemy content definitions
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
#include "enemy_def.h"
#include "content_load.h"
#include <assert.h>
#include <string.h>

/**
 * @brief Valid enemy entry converts
 *
 * @param none
 * @return none
 */
static void test_valid(void) {
  content_table_t t;
  enemy_def_t e;
  content_init(&t);
  content_add(&t, "slime", CONTENT_ENEMY, 10);
  assert(enemy_from_entry(content_get(&t, 0), &e));
  assert(strcmp(e.name, "slime") == 0 && e.hp == 10);
}

/**
 * @brief Wrong kind is rejected
 *
 * @param none
 * @return none
 */
static void test_kind(void) {
  content_table_t t;
  enemy_def_t e;
  content_init(&t);
  content_add(&t, "potion", CONTENT_ITEM, 5);
  assert(!enemy_from_entry(content_get(&t, 0), &e));
}

/**
 * @brief Bad value is rejected
 *
 * @param none
 * @return none
 */
static void test_value(void) {
  content_entry_t c;
  enemy_def_t e;
  strcpy(c.name, "slime");
  c.kind = CONTENT_ENEMY;
  c.value = 0;
  assert(!enemy_from_entry(&c, &e));
}

/**
 * @brief Every enemy of the content file is built, in file order
 *
 * @param none
 * @return none
 */
static void test_file(void) {
  content_table_t t;
  load_report_t r;
  enemy_def_t defs[CONTENT_MAX];
  assert(content_load_file(&t, "assets/content.txt", &r));
  assert(enemy_defs_from(&t, defs, CONTENT_MAX) == 2);
  assert(defs[0].hp == 30 && defs[1].hp == 90);
}

/**
 * @brief A table with a duplicate name builds nothing
 *
 * @param none
 * @return none
 */
static void test_invalid_table(void) {
  content_table_t t;
  enemy_def_t defs[CONTENT_MAX];
  content_init(&t);
  content_add(&t, "twin", CONTENT_ENEMY, 5);
  content_add(&t, "twin", CONTENT_ENEMY, 5);
  assert(enemy_defs_from(&t, defs, CONTENT_MAX) == 0);
}

/**
 * @brief No more than the capacity is written
 *
 * @param none
 * @return none
 */
static void test_capacity(void) {
  content_table_t t;
  enemy_def_t one[1];
  content_init(&t);
  content_load_text(&t, "enemy aa 5\nenemy bb 6\n");
  assert(enemy_defs_from(&t, one, 1) == 1 && one[0].hp == 5);
}

int main(void) {
  test_valid(), test_kind();
  test_value(), test_file();
  test_invalid_table(), test_capacity();
  return 0;
}
