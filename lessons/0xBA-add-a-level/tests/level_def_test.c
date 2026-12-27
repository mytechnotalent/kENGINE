/**
 * @file level_def_test.c
 * @brief Tests for level content definitions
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
#include "level_def.h"
#include "content_load.h"
#include "level_map.h"
#include <assert.h>
#include <string.h>

/**
 * @brief Valid level entry converts
 *
 * @param none
 * @return none
 */
static void test_valid(void) {
  content_table_t t;
  level_def_t l;
  content_init(&t);
  content_add(&t, "dungeon", CONTENT_LEVEL, 8);
  assert(level_from_entry(content_get(&t, 0), &l));
  assert(strcmp(l.name, "dungeon") == 0 && l.rooms == 8);
}

/**
 * @brief Wrong kind is rejected
 *
 * @param none
 * @return none
 */
static void test_kind(void) {
  content_table_t t;
  level_def_t l;
  content_init(&t);
  content_add(&t, "potion", CONTENT_ITEM, 5);
  assert(!level_from_entry(content_get(&t, 0), &l));
}

/**
 * @brief Bad value is rejected
 *
 * @param none
 * @return none
 */
static void test_value(void) {
  content_entry_t c;
  level_def_t l;
  strcpy(c.name, "dungeon");
  c.kind = CONTENT_LEVEL;
  c.value = 0;
  assert(!level_from_entry(&c, &l));
}

/**
 * @brief Every level of the content file is built, in file order
 *
 * @param none
 * @return none
 */
static void test_file(void) {
  content_table_t t;
  load_report_t r;
  level_def_t defs[CONTENT_MAX];
  assert(content_load_file(&t, "assets/content.txt", &r));
  assert(level_defs_from(&t, defs, CONTENT_MAX) == 3);
  assert(defs[0].rooms == 3 && defs[1].rooms == 4);
}

/**
 * @brief A table with a duplicate name builds nothing
 *
 * @param none
 * @return none
 */
static void test_invalid_table(void) {
  content_table_t t;
  level_def_t defs[CONTENT_MAX];
  content_init(&t);
  content_add(&t, "twin", CONTENT_LEVEL, 5);
  content_add(&t, "twin", CONTENT_LEVEL, 5);
  assert(level_defs_from(&t, defs, CONTENT_MAX) == 0);
}

/**
 * @brief No more than the capacity is written
 *
 * @param none
 * @return none
 */
static void test_capacity(void) {
  content_table_t t;
  level_def_t one[1];
  content_init(&t);
  content_load_text(&t, "level aa 5\nlevel bb 6\n");
  assert(level_defs_from(&t, one, 1) == 1 && one[0].rooms == 5);
}

/**
 * @brief Every shipped level has a good map
 *
 * @param none
 * @return none
 */
static void test_maps(void) {
  const level_def_t defs[] = {{"dungeon", 3}, {"ruins", 4}, {"boss", 2}};
  schema_map_t m;
  for (int i = 0; i < 3; ++i)
    assert(strcmp(level_map_check(&defs[i], &m), "ok") == 0);
}

/**
 * @brief A wrong room count and a missing map are reported
 *
 * @param none
 * @return none
 */
static void test_bad_maps(void) {
  const level_def_t wrong = {"dungeon", 8}, lost = {"attic", 1};
  schema_map_t m;
  const char *err = level_map_check(&wrong, &m);
  assert(strcmp(err, "room count differs from the map") == 0);
  err = level_map_check(&lost, &m);
  assert(strcmp(err, "map file missing or not JSON") == 0);
}

int main(void) {
  test_valid(), test_kind();
  test_value(), test_file();
  test_invalid_table(), test_capacity();
  test_maps(), test_bad_maps();
  return 0;
}
