/**
 * @file metadata_test.c
 * @brief Tests for map metadata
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

#include "metadata.h"
#include "meta_load.h"
#include <assert.h>
#include <string.h>

/**
 * @brief Defaults are valid
 *
 * @param none
 * @return none
 */
static void test_init(void) {
  map_meta_t m;
  meta_init(&m);
  assert(meta_valid(&m));
  assert(strcmp(m.name, "untitled") == 0);
}

/**
 * @brief Name can be set
 *
 * @param none
 * @return none
 */
static void test_name(void) {
  map_meta_t m;
  meta_init(&m);
  meta_set_name(&m, "Dungeon 01");
  assert(strcmp(m.name, "Dungeon 01") == 0);
}

/**
 * @brief Null becomes empty
 *
 * @param none
 * @return none
 */
static void test_null(void) {
  map_meta_t m;
  meta_init(&m);
  meta_set_name(&m, NULL);
  assert(!meta_valid(&m));
}

/**
 * @brief Version and par time are checked
 *
 * @param none
 * @return none
 */
static void test_numbers(void) {
  map_meta_t m;
  meta_init(&m);
  meta_set_info(&m, 0, -1);
  assert(!meta_valid(&m));
  assert(strcmp(meta_error(&m), "bad version") == 0);
}

/**
 * @brief Bad par time is reported
 *
 * @param none
 * @return none
 */
static void test_par(void) {
  map_meta_t m;
  meta_init(&m);
  meta_set_info(&m, 1, -5);
  assert(strcmp(meta_error(&m), "bad par time") == 0);
}

/**
 * @brief Every field comes out of the map file
 *
 * @param none
 * @return none
 */
static void test_file(void) {
  map_meta_t m;
  assert(meta_load(&m, "assets/maps/dungeon.json"));
  assert(strcmp(m.name, "The Dungeon") == 0);
  assert(strcmp(m.author, "Kevin Thomas") == 0);
  assert(m.version == 1 && m.par_time == 90 && meta_valid(&m));
}

/**
 * @brief Missing properties keep their defaults
 *
 * @param none
 * @return none
 */
static void test_defaults(void) {
  map_meta_t m;
  assert(meta_from_map(&m, "{\"properties\": []}"));
  assert(strcmp(m.name, "untitled") == 0 && meta_valid(&m));
}

/**
 * @brief A negative number in the file is caught by the validator
 *
 * @param none
 * @return none
 */
static void test_bad_number(void) {
  map_meta_t m;
  const char *text =
      "{\"properties\": [{\"name\": \"par_time\", \"value\": -3}]}";
  assert(meta_from_map(&m, text));
  assert(strcmp(meta_error(&m), "bad par time") == 0);
}

/**
 * @brief A missing file is reported
 *
 * @param none
 * @return none
 */
static void test_no_file(void) {
  map_meta_t m;
  assert(!meta_load(&m, "assets/maps/missing.json"));
}

int main(void) {
  test_init(), test_name();
  test_null(), test_numbers();
  test_par(), test_file();
  test_defaults(), test_bad_number();
  test_no_file();
  return 0;
}
