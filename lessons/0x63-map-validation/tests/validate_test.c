/**
 * @file validate_test.c
 * @brief Tests for the map validator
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
 * FROM, CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS
 * IN THE SOFTWARE.
 */

#include "validate.h"
#include <assert.h>
#include <string.h>

// Four open cells, copied into every test map.
static const int OPEN[] = {1, 1, 1, 1};

/**
 * @brief A clean 4x4 room with one sector and a spawn
 *
 * @param none
 * @return map
 */
static tiled_map_t make_map(void) {
  tiled_map_t m = {0};
  m.width = 2, m.height = 2, m.def_count = 2;
  m.defs[1] = (sector_def_t){0, 3, 7}, m.defined[1] = true;
  memcpy(m.cells, OPEN, sizeof OPEN);
  m.has_spawn = true, m.spawn = (Vector2){1, 1};
  return m;
}

/**
 * @brief A clean map reports nothing
 *
 * @param none
 * @return none
 */
static void test_valid(void) {
  report_t r;
  tiled_map_t m = make_map();
  validate_map(&m, &r);
  assert(report_ok(&r));
}

/**
 * @brief An undefined sector is reported
 *
 * @param none
 * @return none
 */
static void test_undefined(void) {
  report_t r;
  tiled_map_t m = make_map();
  m.cells[2] = 9;
  validate_map(&m, &r);
  assert(!report_ok(&r) && r.list[0].kind == ISSUE_UNDEFINED);
}

/**
 * @brief A ceiling at or below the floor is reported
 *
 * @param none
 * @return none
 */
static void test_heights(void) {
  report_t r;
  tiled_map_t m = make_map();
  m.defs[1].ceil = 0.0f;
  validate_map(&m, &r);
  assert(r.list[0].kind == ISSUE_HEIGHTS);
}

/**
 * @brief A missing spawn is reported
 *
 * @param none
 * @return none
 */
static void test_spawn_missing(void) {
  report_t r;
  tiled_map_t m = make_map();
  m.has_spawn = false;
  validate_map(&m, &r);
  assert(r.list[0].kind == ISSUE_SPAWN_MISSING);
}

/**
 * @brief A spawn in a wall is reported
 *
 * @param none
 * @return none
 */
static void test_spawn_solid(void) {
  report_t r;
  tiled_map_t m = make_map();
  m.cells[3] = 0;
  validate_map(&m, &r);
  assert(r.list[0].kind == ISSUE_SPAWN_SOLID);
}

/**
 * @brief A thing outside the grid is reported
 *
 * @param none
 * @return none
 */
static void test_thing(void) {
  report_t r;
  tiled_map_t m = make_map();
  m.things[0] = (thing_t){9, 9, "x"}, m.thing_count = 1;
  validate_map(&m, &r);
  assert(r.list[0].kind == ISSUE_THING_OUTSIDE);
}

/**
 * @brief A walled-off open cell is reported as unreachable
 *
 * @param none
 * @return none
 */
static void test_unreachable(void) {
  report_t r;
  tiled_map_t m = make_map();
  m.cells[1] = 0, m.cells[2] = 0;
  validate_map(&m, &r);
  assert(r.list[0].kind == ISSUE_UNREACHABLE);
}

/**
 * @brief Fill the grid with an undefined sector
 *
 * @param m map
 * @return none
 */
static void fill_bad(tiled_map_t *m) {
  m->width = 4, m->height = 4;
  for (int i = 0; i < 16; ++i)
    m->cells[i] = 9;
}

/**
 * @brief The report stops at its capacity
 *
 * @param none
 * @return none
 */
static void test_capacity(void) {
  report_t r;
  tiled_map_t m = make_map();
  fill_bad(&m);
  validate_map(&m, &r);
  assert(r.count == ISSUE_MAX);
}

/**
 * @brief Names are bounded
 *
 * @param none
 * @return none
 */
static void test_names(void) {
  assert(issue_name(ISSUE_SIZE)[0] == 's');
  assert(issue_name((issue_kind_t)99)[0] == '?');
}

/**
 * @brief A spawn far outside the grid is reported and never followed
 *
 * @param none
 * @return none
 */
static void test_spawn_outside(void) {
  report_t r;
  tiled_map_t m = make_map();
  m.spawn = (Vector2){-10, 0};
  validate_map(&m, &r);
  assert(r.count == 1 && r.list[0].kind == ISSUE_SPAWN_SOLID);
}

/**
 * @brief A lower id without its own definition is reported
 *
 * @param none
 * @return none
 */
static void test_gap(void) {
  report_t r;
  tiled_map_t m = make_map();
  m.def_count = 4, m.defined[3] = true, m.cells[0] = 2;
  validate_map(&m, &r);
  assert(r.count == 1 && r.list[0].kind == ISSUE_UNDEFINED);
}

/**
 * @brief A linedef tag must belong to a sector
 *
 * @param none
 * @return none
 */
static void test_tag(void) {
  report_t r;
  tiled_map_t m = make_map();
  m.lines[0] = (linedef_t){{1, 0}, {1, 1}, 1, 7};
  m.lines[1] = (linedef_t){{1, 0}, {1, 1}, 1, 8}, m.line_count = 2;
  validate_map(&m, &r);
  assert(r.count == 1 && r.list[0].kind == ISSUE_TAG);
}

/**
 * @brief A map the loader refused gives one issue
 *
 * @param none
 * @return none
 */
static void test_load(void) {
  report_t r;
  tiled_map_t m;
  assert(!tiled_load(&m, "not json"));
  validate_map(&m, &r);
  assert(r.count == 1 && r.list[0].kind == ISSUE_LOAD);
}

/**
 * @brief A size whose product overflows an int is refused
 *
 * @param none
 * @return none
 */
static void test_size(void) {
  report_t r;
  tiled_map_t m = make_map();
  m.width = 65536, m.height = 65536;
  validate_map(&m, &r);
  assert(r.count == 1 && r.list[0].kind == ISSUE_SIZE);
}

/**
 * @brief Dropped objects are reported
 *
 * @param none
 * @return none
 */
static void test_dropped(void) {
  report_t r;
  tiled_map_t m = make_map();
  m.dropped = 2;
  validate_map(&m, &r);
  assert(r.count == 1 && r.list[0].kind == ISSUE_DROPPED);
}

int main(void) {
  test_valid(), test_undefined(), test_heights();
  test_spawn_missing(), test_spawn_solid(), test_spawn_outside();
  test_thing(), test_unreachable(), test_capacity(), test_names();
  test_gap(), test_tag(), test_load(), test_size(), test_dropped();
  return 0;
}
