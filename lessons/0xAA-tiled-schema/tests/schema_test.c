/**
 * @file schema_test.c
 * @brief Tests for Tiled map schema checks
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

#include "schema.h"
#include "schema_read.h"
#include <assert.h>
#include <string.h>

/**
 * @brief Set valid base fields
 *
 * @param m map
 * @return none
 */
static void set_base(schema_map_t *m) {
  schema_init(m);
  m->version = SCHEMA_VERSION, m->orthogonal = true;
  m->tile_w = 64, m->tile_h = 64;
  m->width = 20, m->height = 15;
}

/**
 * @brief Add the required layers to a map
 *
 * @param m map
 * @return none
 */
static void add_required(schema_map_t *m) {
  schema_add_layer(m, "sectors", true);
  schema_add_layer(m, "sector_defs", false);
  schema_add_layer(m, "things", false);
}

/**
 * @brief Build a valid map
 *
 * @param m map
 * @return none
 */
static void make_good(schema_map_t *m) {
  set_base(m);
  add_required(m);
}

/**
 * @brief A good map is valid
 *
 * @param none
 * @return none
 */
static void test_good(void) {
  schema_map_t m;
  make_good(&m);
  assert(schema_valid(&m));
  assert(strcmp(schema_error(&m), "ok") == 0);
}

/**
 * @brief Wrong tile size is rejected
 *
 * @param none
 * @return none
 */
static void test_tile_size(void) {
  schema_map_t m;
  make_good(&m);
  m.tile_w = 32;
  assert(!schema_valid(&m));
}

/**
 * @brief Zero size is rejected
 *
 * @param none
 * @return none
 */
static void test_size(void) {
  schema_map_t m;
  make_good(&m);
  m.width = 0;
  assert(!schema_valid(&m));
}

/**
 * @brief Missing layer is rejected
 *
 * @param none
 * @return none
 */
static void test_missing_layer(void) {
  schema_map_t m;
  set_base(&m);
  schema_add_layer(&m, "sectors", true);
  assert(!schema_valid(&m));
}

/**
 * @brief Add layer respects limit
 *
 * @param none
 * @return none
 */
static void test_limit(void) {
  schema_map_t m;
  schema_init(&m);
  for (int i = 0; i < SCHEMA_MAX_LAYERS; ++i)
    assert(schema_add_layer(&m, "x", true));
  assert(!schema_add_layer(&m, "extra", true));
}

/**
 * @brief Null name is rejected
 *
 * @param none
 * @return none
 */
static void test_null(void) {
  schema_map_t m;
  schema_init(&m);
  assert(!schema_add_layer(&m, NULL, true));
  assert(!schema_has_layer(&m, NULL));
}

/**
 * @brief A layer nobody knows is rejected
 *
 * @param none
 * @return none
 */
static void test_unknown_layer(void) {
  schema_map_t m;
  make_good(&m);
  schema_add_layer(&m, "wals", true);
  assert(strcmp(schema_error(&m), "unknown layer name") == 0);
}

/**
 * @brief A known layer of the wrong kind is rejected
 *
 * @param none
 * @return none
 */
static void test_wrong_kind(void) {
  schema_map_t m;
  make_good(&m);
  schema_add_layer(&m, "linedefs", true);
  assert(strcmp(schema_error(&m), "layer has the wrong kind") == 0);
}

/**
 * @brief A map without the version property is rejected
 *
 * @param none
 * @return none
 */
static void test_version(void) {
  schema_map_t m;
  make_good(&m);
  m.version = 0;
  assert(strcmp(schema_error(&m), "schema_version must be 1") == 0);
}

/**
 * @brief Isometric maps are rejected
 *
 * @param none
 * @return none
 */
static void test_isometric(void) {
  schema_map_t m;
  make_good(&m);
  m.orthogonal = false;
  assert(strcmp(schema_error(&m), "map must be orthogonal and finite") == 0);
}

/**
 * @brief Infinite maps are rejected
 *
 * @param none
 * @return none
 */
static void test_infinite(void) {
  schema_map_t m;
  make_good(&m);
  m.infinite = true;
  assert(strcmp(schema_error(&m), "map must be orthogonal and finite") == 0);
}

/**
 * @brief The dungeon file follows the schema and has three sectors
 *
 * @param none
 * @return none
 */
static void test_file(void) {
  schema_map_t m;
  assert(schema_read_file(&m, "assets/maps/dungeon.json"));
  assert(strcmp(schema_error(&m), "ok") == 0);
  assert(m.layer_count == 7 && m.sector_count == 3);
  assert(m.width == 10 && m.height == 8 && m.tile_w == 64);
}

/**
 * @brief A misspelled layer name in a file is found
 *
 * @param none
 * @return none
 */
static void test_broken_file(void) {
  schema_map_t m;
  assert(schema_read_file(&m, "assets/maps/broken.json"));
  assert(strcmp(schema_error(&m), "unknown layer name") == 0);
}

/**
 * @brief A missing file and a broken text are not maps
 *
 * @param none
 * @return none
 */
static void test_no_map(void) {
  schema_map_t m;
  assert(!schema_read_file(&m, "assets/maps/missing.json"));
  assert(!schema_read(&m, "{\"layers\": [") && !schema_valid(&m));
}

// A sector with id 9 but no tag, and a linedef that asks for tag 9.
static const char *const lost_tag =
    "{\"layers\": [{\"name\": \"sector_defs\", \"objects\": [{\"properties\": "
    "[{\"name\": \"id\", \"value\": 9}]}]}, {\"name\": \"linedefs\", "
    "\"objects\": [{\"properties\": [{\"name\": \"tag\", \"value\": 9}]}]}]}";

/**
 * @brief The reader compares the tag with sector tags, not with sector ids
 *
 * @param none
 * @return none
 */
static void test_lost_tag(void) {
  schema_map_t m;
  assert(schema_read(&m, lost_tag) && m.bad_tag == 9);
}

/**
 * @brief A tag that names no sector makes the map invalid
 *
 * @param none
 * @return none
 */
static void test_tag(void) {
  schema_map_t m;
  make_good(&m);
  m.bad_tag = 9;
  assert(strcmp(schema_error(&m), "linedef tag has no sector") == 0);
}

int main(void) {
  test_good(), test_tile_size(), test_size();
  test_missing_layer(), test_limit(), test_null();
  test_unknown_layer(), test_wrong_kind(), test_version();
  test_isometric(), test_infinite(), test_file(), test_broken_file();
  test_no_map(), test_lost_tag(), test_tag();
  return 0;
}
