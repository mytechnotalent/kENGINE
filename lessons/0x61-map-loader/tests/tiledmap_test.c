/**
 * @file tiledmap_test.c
 * @brief Tests for the Tiled map loader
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

#include "tiledmap.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

// Definition of sector 1, the pieces every good test map uses.
#define DEF1                                                                   \
  "{\"properties\": [{\"name\": \"id\", \"value\": 1},"                        \
  "{\"name\": \"floor\", \"value\": 2},"                                       \
  "{\"name\": \"ceil\", \"value\": 5},"                                        \
  "{\"name\": \"tag\", \"value\": 7}]}"
// Definition of sector 3 only.
#define DEF3 "{\"properties\": [{\"name\": \"id\", \"value\": 3}]}"
// A player start in cell (1, 0) of a map with 16-pixel tiles.
#define START "{\"type\": \"player_start\", \"x\": 24, \"y\": 8}"
// A line from (1, 0) to (1, 2) in cells, special 4, tag 7.
#define LINE                                                                   \
  "{\"x\": 16, \"y\": 0, \"polyline\": [{\"x\": 0, \"y\": 0},"                 \
  "{\"x\": 0, \"y\": 32}], \"properties\": ["                                  \
  "{\"name\": \"special\", \"value\": 4},"                                     \
  "{\"name\": \"tag\", \"value\": 7}]}"
// Version property of a good map.
#define V1 "{\"name\": \"schema_version\", \"value\": 1}"

/**
 * @brief The parts of a generated test map
 */
typedef struct {
  const char *version; // Map properties.
  int w, h;            // Size written to the header.
  int n;               // Numbers written in each tile layer.
  const char *gid;     // The number repeated in every tile layer.
  const char *walls;   // Name written for the walls layer.
  const char *defs;    // Objects of sector_defs.
  const char *things;  // Objects of things.
  const char *lines;   // Objects of linedefs.
} spec_t;

// A good 2x2 map.
static const spec_t GOOD = {V1, 2, 2, 4, "1", "walls", DEF1, START, ""};
// Generated map text and its length.
static char text[262144];
static int used;
// Map under test, static because it is large.
static tiled_map_t m;

/**
 * @brief Append text to the generated map
 *
 * @param s text
 * @return none
 */
static void put(const char *s) {
  used += snprintf(text + used, sizeof(text) - (size_t)used, "%s", s);
}

/**
 * @brief Append one tile layer
 *
 * @param name layer name
 * @param s parts
 * @return none
 */
static void put_grid(const char *name, const spec_t *s) {
  put("{\"name\": \""), put(name), put("\", \"data\": [");
  for (int i = 0; i < s->n; ++i)
    put(i > 0 ? "," : ""), put(s->gid);
  put("]},");
}

/**
 * @brief Append one object layer
 *
 * @param name layer name
 * @param objects objects text
 * @return none
 */
static void put_objects(const char *name, const char *objects) {
  put("{\"name\": \""), put(name), put("\", \"objects\": [");
  put(objects), put("]}");
}

/**
 * @brief Append the header
 *
 * @param s parts
 * @return none
 */
static void put_header(const spec_t *s) {
  used = snprintf(text, sizeof(text),
                  "{\"width\": %d, \"height\": %d, \"tilewidth\": 16,"
                  "\"properties\": [%s], \"layers\": [",
                  s->w, s->h, s->version);
}

/**
 * @brief Append the four tile layers
 *
 * @param s parts
 * @return none
 */
static void put_grids(const spec_t *s) {
  put_grid("sectors", s), put_grid(s->walls, s);
  put_grid("floors", s), put_grid("ceilings", s);
}

/**
 * @brief Build a map from its parts and load it
 *
 * @param s parts
 * @return load result
 */
static tiled_error_t load(spec_t s) {
  put_header(&s), put_grids(&s);
  put_objects("sector_defs", s.defs), put(",");
  put_objects("things", s.things), put(",");
  put_objects("linedefs", s.lines), put("]}");
  assert(tiled_load(&m, text) == (m.error == TILED_OK));
  return m.error;
}

/**
 * @brief The good map loads with its sizes, tile ids and definition
 *
 * @param none
 * @return none
 */
static void test_load(void) {
  assert(load(GOOD) == TILED_OK);
  assert(m.width == 2 && m.height == 2 && m.tile == 16.0f);
  assert(m.cells[0] == 1 && m.walls[1] == 1);
  assert(m.floors[2] == 1 && m.ceilings[3] == 1);
  assert(m.defs[1].floor == 2.0f && m.defs[1].ceil == 5.0f);
  assert(m.defs[1].tag == 7);
}

/**
 * @brief A map without schema_version 1 is refused
 *
 * @param none
 * @return none
 */
static void test_schema(void) {
  spec_t s = GOOD;
  s.version = "";
  assert(load(s) == TILED_SCHEMA);
  s.version = "{\"name\": \"schema_version\", \"value\": 2}";
  assert(load(s) == TILED_SCHEMA);
}

/**
 * @brief A missing or short tile layer is refused and leaves no cells
 *
 * @param none
 * @return none
 */
static void test_layers(void) {
  spec_t s = GOOD;
  s.walls = "wals";
  assert(load(s) == TILED_LAYER && m.width == 0);
  s = GOOD, s.n = 3;
  assert(load(s) == TILED_LAYER && m.width == 0);
}

/**
 * @brief A size whose product overflows an int is refused
 *
 * @param none
 * @return none
 */
static void test_size_overflow(void) {
  spec_t s = GOOD;
  s.w = 65536, s.h = 65536, s.n = 0;
  assert(load(s) == TILED_SIZE && m.width == 0);
}

/**
 * @brief An empty map and one cell too many are refused
 *
 * @param none
 * @return none
 */
static void test_size(void) {
  spec_t s = GOOD;
  s.w = 0, s.h = 2;
  assert(load(s) == TILED_SIZE);
  s.w = MAP_MAX + 1, s.h = 1;
  assert(load(s) == TILED_SIZE);
}

/**
 * @brief The largest map fits the parser and every array
 *
 * @param none
 * @return none
 */
static void test_largest(void) {
  spec_t s = GOOD;
  s.w = 64, s.h = 64, s.n = MAP_MAX;
  assert(load(s) == TILED_OK);
  assert(m.cells[MAP_MAX - 1] == 1 && m.ceilings[MAP_MAX - 1] == 1);
}

/**
 * @brief A flipped GID loses its flags
 *
 * @param none
 * @return none
 */
static void test_flags(void) {
  spec_t s = GOOD;
  s.gid = "2147483649";
  assert(load(s) == TILED_OK && m.cells[0] == 1);
}

/**
 * @brief A negative or infinite GID is refused
 *
 * @param none
 * @return none
 */
static void test_bad_gid(void) {
  spec_t s = GOOD;
  s.gid = "-1";
  assert(load(s) == TILED_LAYER);
  s.gid = "1e999";
  assert(load(s) == TILED_LAYER);
}

/**
 * @brief Cells need their own definition, not only a higher one
 *
 * @param none
 * @return none
 */
static void test_undefined(void) {
  spec_t s = GOOD;
  s.defs = DEF3;
  assert(load(s) == TILED_SECTOR);
  assert(tiled_defined(&m, 3) && !tiled_defined(&m, 1));
  assert(!tiled_defined(&m, 0) && !tiled_defined(&m, 9999));
}

/**
 * @brief Pixel positions become cells, rounding down
 *
 * @param none
 * @return none
 */
static void test_spawn(void) {
  spec_t s = GOOD;
  assert(load(s) == TILED_OK && m.spawn.x == 1.0f && m.spawn.y == 0.0f);
  s.things = "{\"type\": \"player_start\", \"x\": -10, \"y\": 40}";
  assert(load(s) == TILED_OK && m.spawn.x == -1.0f && m.spawn.y == 2.0f);
  s.things = "";
  assert(load(s) == TILED_SPAWN && !m.has_spawn);
}

/**
 * @brief An object with an empty type is known by its name
 *
 * @param none
 * @return none
 */
static void test_name(void) {
  spec_t s = GOOD;
  s.things = START ",{\"type\": \"\", \"name\": \"enemy_imp\","
                   "\"x\": 8, \"y\": 40}";
  assert(load(s) == TILED_OK && m.thing_count == 1);
  assert(strcmp(m.things[0].type, "enemy_imp") == 0);
  assert(m.things[0].x == 0 && m.things[0].y == 2);
}

/**
 * @brief A huge coordinate is refused instead of converted
 *
 * @param none
 * @return none
 */
static void test_huge(void) {
  spec_t s = GOOD;
  s.things = START ",{\"type\": \"lamp\", \"x\": 1e999, \"y\": 40}";
  assert(load(s) == TILED_OK);
  assert(m.things[0].x == 0 && m.things[0].y == 2);
}

/**
 * @brief Write n imps and then the player start
 *
 * @param out destination
 * @param cap capacity
 * @param n number of imps
 * @return none
 */
static void crowd(char *out, size_t cap, int n) {
  size_t at = 0;
  for (int i = 0; i < n; ++i)
    at += (size_t)snprintf(out + at, cap - at, "{\"type\": \"imp\"},");
  snprintf(out + at, cap - at, "%s", START);
}

/**
 * @brief Things past the limit are counted and the spawn is still found
 *
 * @param none
 * @return none
 */
static void test_crowd(void) {
  static char things[32768];
  spec_t s = GOOD;
  crowd(things, sizeof(things), THING_MAX + 3);
  s.things = things;
  assert(load(s) == TILED_OK);
  assert(m.thing_count == THING_MAX && m.dropped == 3 && m.has_spawn);
}

/**
 * @brief A linedef keeps its end points, special and tag
 *
 * @param none
 * @return none
 */
static void test_lines(void) {
  spec_t s = GOOD;
  s.lines = LINE;
  assert(load(s) == TILED_OK && m.line_count == 1);
  assert(m.lines[0].a.x == 1.0f && m.lines[0].b.y == 2.0f);
  assert(m.lines[0].special == 4 && m.lines[0].tag == 7);
}

/**
 * @brief Broken text is refused, and every result has a name
 *
 * @param none
 * @return none
 */
static void test_errors(void) {
  assert(!tiled_load(&m, "not json") && m.error == TILED_JSON);
  assert(!tiled_load(&m, "[]") && m.error == TILED_SCHEMA);
  assert(strcmp(tiled_error_name(TILED_SPAWN), "no player_start") == 0);
  assert(strcmp(tiled_error_name((tiled_error_t)99), "?") == 0);
}

int main(void) {
  test_load(), test_schema(), test_layers();
  test_size(), test_size_overflow(), test_largest();
  test_flags(), test_bad_gid(), test_undefined();
  test_spawn(), test_name(), test_huge();
  test_crowd(), test_lines(), test_errors();
  return 0;
}
