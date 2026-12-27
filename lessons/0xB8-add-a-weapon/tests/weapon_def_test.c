/**
 * @file weapon_def_test.c
 * @brief Tests for weapon content definitions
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
#include "weapon_def.h"
#include "content_load.h"
#include <assert.h>
#include <string.h>

/**
 * @brief Valid weapon entry converts
 *
 * @param none
 * @return none
 */
static void test_valid(void) {
  content_table_t t;
  weapon_def_t w;
  content_init(&t);
  content_add(&t, "sword", CONTENT_WEAPON, 5);
  assert(weapon_from_entry(content_get(&t, 0), &w));
  assert(strcmp(w.name, "sword") == 0 && w.damage == 5);
}

/**
 * @brief Wrong kind is rejected
 *
 * @param none
 * @return none
 */
static void test_kind(void) {
  content_table_t t;
  weapon_def_t w;
  content_init(&t);
  content_add(&t, "potion", CONTENT_ITEM, 5);
  assert(!weapon_from_entry(content_get(&t, 0), &w));
}

/**
 * @brief Bad value is rejected
 *
 * @param none
 * @return none
 */
static void test_value(void) {
  content_entry_t e;
  weapon_def_t w;
  strcpy(e.name, "sword");
  e.kind = CONTENT_WEAPON;
  e.value = 0;
  assert(!weapon_from_entry(&e, &w));
}

/**
 * @brief Every weapon of the content file is built, in file order
 *
 * @param none
 * @return none
 */
static void test_file(void) {
  content_table_t t;
  load_report_t r;
  weapon_def_t defs[CONTENT_MAX];
  assert(content_load_file(&t, "assets/content.txt", &r));
  assert(weapon_defs_from(&t, defs, CONTENT_MAX) == 2);
  assert(defs[0].damage == 12 && defs[1].damage == 35);
}

/**
 * @brief A table with a duplicate name builds nothing
 *
 * @param none
 * @return none
 */
static void test_invalid_table(void) {
  content_table_t t;
  weapon_def_t defs[CONTENT_MAX];
  content_init(&t);
  content_add(&t, "twin", CONTENT_WEAPON, 5);
  content_add(&t, "twin", CONTENT_WEAPON, 5);
  assert(weapon_defs_from(&t, defs, CONTENT_MAX) == 0);
}

/**
 * @brief No more than the capacity is written
 *
 * @param none
 * @return none
 */
static void test_capacity(void) {
  content_table_t t;
  weapon_def_t one[1];
  content_init(&t);
  content_load_text(&t, "weapon aa 5\nweapon bb 6\n");
  assert(weapon_defs_from(&t, one, 1) == 1 && one[0].damage == 5);
}

int main(void) {
  test_valid(), test_kind();
  test_value(), test_file();
  test_invalid_table(), test_capacity();
  return 0;
}
