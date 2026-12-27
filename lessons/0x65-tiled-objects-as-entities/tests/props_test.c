/**
 * @file props_test.c
 * @brief Tests for reading object properties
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

#include "props.h"
#include <assert.h>
#include <string.h>

// Two objects at tile size 16, one with properties.
static const char *SAMPLE =
    "{\"tilewidth\": 16, \"layers\": [{\"name\": \"things\", \"objects\": ["
    "{\"type\": \"enemy_imp\", \"x\": 32, \"y\": 16, \"properties\": ["
    "{\"name\": \"hp\", \"value\": 30}, {\"name\": \"speed\", \"value\": "
    "1.5}]},"
    "{\"type\": \"item_shotgun\", \"x\": 0, \"y\": 48}]}]}";

/**
 * @brief Objects keep their type, cell and properties
 *
 * @param none
 * @return none
 */
static void test_load(void) {
  props_list_t l;
  assert(props_load(&l, SAMPLE));
  assert(l.count == 2);
  assert(l.items[0].x == 2 && l.items[0].y == 1);
  assert(l.items[0].hp == 30 && l.items[0].speed == 1.5f);
  assert(strcmp(l.items[0].type, "enemy_imp") == 0);
}

/**
 * @brief Missing properties take their defaults
 *
 * @param none
 * @return none
 */
static void test_defaults(void) {
  props_list_t l;
  props_load(&l, SAMPLE);
  assert(l.items[1].hp == 1 && l.items[1].speed == 0.0f);
}

/**
 * @brief A map without a things layer is empty, not an error
 *
 * @param none
 * @return none
 */
static void test_missing_layer(void) {
  props_list_t l;
  assert(props_load(&l, "{\"tilewidth\": 8, \"layers\": []}"));
  assert(l.count == 0);
}

/**
 * @brief Invalid JSON is an error
 *
 * @param none
 * @return none
 */
static void test_bad_json(void) {
  props_list_t l;
  assert(!props_load(&l, "nope"));
}

/**
 * @brief A tile size of zero is refused instead of divided by
 *
 * @param none
 * @return none
 */
static void test_bad_tile(void) {
  props_list_t l;
  assert(!props_load(&l, "{\"tilewidth\": 0, \"layers\": []}"));
  assert(!props_load(&l, "{\"layers\": []}") && l.count == 0);
}

// The player start, a thing with an empty type and one left of the map.
static const char *EDGES =
    "{\"tilewidth\": 16, \"layers\": [{\"name\": \"things\", \"objects\": ["
    "{\"type\": \"player_start\", \"x\": 0, \"y\": 0},"
    "{\"type\": \"\", \"name\": \"light_torch\", \"x\": -10, \"y\": 1e999}]}]}";

/**
 * @brief The player start is no entity, names stand in for empty types
 *
 * @param none
 * @return none
 */
static void test_edges(void) {
  props_list_t l;
  assert(props_load(&l, EDGES) && l.count == 1);
  assert(strcmp(l.items[0].type, "light_torch") == 0);
  assert(l.items[0].x == -1 && l.items[0].y == 0);
}

int main(void) {
  test_load(), test_defaults();
  test_missing_layer(), test_bad_json();
  test_bad_tile(), test_edges();
  return 0;
}
