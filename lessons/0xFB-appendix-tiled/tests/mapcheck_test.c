/**
 * @file mapcheck_test.c
 * @brief Tests the map checker with a good map and damaged ones
 * @author Kevin Thomas
 * @date December 26, 2026
 *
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
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS
 * IN THE SOFTWARE.
 */

#include "mapcheck.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

// Too large for the stack.
static level_t level;
static problems_t problems;

/**
 * @brief Load the small map again
 *
 * @param none
 * @return its map, to damage it
 */
static tiled_map_t *fresh(void) {
  assert(level_load(&level, "assets/maps/small.json"));
  return &level.map;
}

/**
 * @brief Whether the damaged map has exactly one problem with these words
 *
 * @param words part of the message
 * @return true when that is so
 */
static bool only(const char *words) {
  return !map_check(&problems, &level) && problems.count == 1 &&
         strstr(problems.text[0], words) != NULL;
}

/**
 * @brief The small map of the chapter has no problem
 *
 * @param none
 * @return none
 */
static void test_good(void) {
  const tiled_map_t *m = fresh();
  assert(map_check(&problems, &level) && problems.count == 0);
  assert(m->width == 10 && m->height == 7 && m->thing_count == 3);
  assert(m->line_count == 3 && m->spawn.x == 2.0f && m->spawn.y == 3.0f);
}

/**
 * @brief A misspelled thing, one inside a wall and one off the map are found
 *
 * @param none
 * @return none
 */
static void test_things(void) {
  strcpy(fresh()->things[0].type, "item_shell"), assert(only("unknown"));
  fresh()->things[1].x = 0, assert(only("open cell"));
  fresh()->things[1].x = 99, assert(only("open cell"));
}

/**
 * @brief A wrong special and a tag without a sector are found
 *
 * @param none
 * @return none
 */
static void test_lines(void) {
  fresh()->lines[0].special = 9, assert(only("no special 9"));
  fresh()->lines[0].special = -1, assert(only("no special -1"));
  fresh()->lines[1].tag = 7, assert(only("no sector has tag 7"));
}

/**
 * @brief A missing exit, a missing key and lost objects are found
 *
 * @param none
 * @return none
 */
static void test_goal(void) {
  fresh()->lines[2].special = SP_NONE, assert(only("the exit"));
  fresh()->lines[0].special = SP_DOOR_BLUE, assert(only("key_blue"));
  strcpy(level.map.things[0].type, "key_blue");
  assert(map_check(&problems, &level));
  fresh()->dropped = 2, assert(only("2 objects did not fit"));
}

int main(void) {
  SetTraceLogLevel(LOG_NONE);
  test_good(), test_things(), test_lines(), test_goal();
  assert(map_file("assets/maps/small.json"));
  assert(!map_file("assets/maps/none.json"));
  printf("mapcheck: good, things, lines, goal, files: ok\n");
  return 0;
}
