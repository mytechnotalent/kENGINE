/**
 * @file harness_test.c
 * @brief Tests for the map test harness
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

#include "harness.h"
#include <assert.h>

// Property list and layers of a small test map.
#define DEF(id, floor, ceil)                                                   \
  "{\"properties\": [{\"name\": \"id\", \"value\": " id "},"                   \
  "{\"name\": \"floor\", \"value\": " floor "},"                               \
  "{\"name\": \"ceil\", \"value\": " ceil "}]}"
#define START "{\"type\": \"player_start\", \"x\": 0, \"y\": 0}"
#define GRID(name, data) "{\"name\": \"" name "\", \"data\": [" data "]},"
#define OBJECTS(name, list) "{\"name\": \"" name "\", \"objects\": [" list "]}"
#define MAP(cells, defs, things)                                               \
  "{\"width\": 2, \"height\": 2, \"tilewidth\": 8,"                            \
  "\"properties\": [{\"name\": \"schema_version\", \"value\": 1}],"            \
  "\"layers\": [" GRID("sectors", cells) GRID("walls", cells)                  \
      GRID("floors", cells) GRID("ceilings", cells)                            \
          OBJECTS("sector_defs", defs) "," OBJECTS("things", things) "]}"

// A valid 2x2 map.
static const char *VALID = MAP("1, 1, 1, 1", DEF("1", "0", "3"), START);

/**
 * @brief A good map is OK and a bad one is invalid
 *
 * @param none
 * @return none
 */
static void test_outcomes(void) {
  assert(map_outcome(VALID) == OUTCOME_OK);
  assert(map_outcome("nope") == OUTCOME_INVALID);
  assert(map_outcome("{\"width\": 1}") == OUTCOME_INVALID);
}

/**
 * @brief The runner counts matches and mismatches
 *
 * @param none
 * @return none
 */
static void test_counts(void) {
  const map_case_t cases[] = {{"right", VALID, OUTCOME_OK},
                              {"also right", "nope", OUTCOME_INVALID},
                              {"wrong", VALID, OUTCOME_INVALID}};
  results_t r = run_cases(cases, 3);
  assert(r.passed == 2 && r.failed == 1);
}

int main(void) {
  test_outcomes();
  test_counts();
  return 0;
}
