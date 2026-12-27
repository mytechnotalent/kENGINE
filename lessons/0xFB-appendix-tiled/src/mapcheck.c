/**
 * @file mapcheck.c
 * @brief Checks a Tiled map against the rules of the game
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
#include "defs.h"
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

/**
 * @brief Note one problem
 *
 * @param p problems
 * @param format text in the style of printf
 * @param ... values for the format
 * @return none
 */
static void add(problems_t *p, const char *format, ...) {
  va_list args;
  va_start(args, format);
  if (p->count < PROBLEM_MAX)
    vsnprintf(p->text[p->count], PROBLEM_LEN, format, args);
  va_end(args);
  ++p->count;
}

/**
 * @brief Whether a type of thing means something to the game
 *
 * @param type type of a map object
 * @return true for the player start and every enemy and item
 */
static bool known(const char *type) {
  return strcmp(type, "player_start") == 0 || kind_find(type) != K_NONE;
}

/**
 * @brief Check one thing: a known type, and not inside a wall
 *
 * @param p problems
 * @param t thing
 * @param v sectors of the level
 * @return none
 */
static void check_thing(problems_t *p, const thing_t *t, sectormap_t v) {
  if (!known(t->type))
    add(p, "thing \"%s\" at %d, %d: unknown type", t->type, t->x, t->y);
  if (sector_id(&v, t->x, t->y) == 0)
    add(p, "%s at %d, %d: not in an open cell", t->type, t->x, t->y);
}

/**
 * @brief Whether a special acts on the sectors with its tag
 *
 * @param special special number
 * @return true for doors, lifts and teleports
 */
static bool needs_tag(int special) {
  return special == SP_DOOR || special == SP_LIFT || special == SP_TELEPORT ||
         (special >= SP_DOOR_RED && special <= SP_DOOR_YELLOW);
}

/**
 * @brief Check the special and the tag of one line
 *
 * @param p problems
 * @param l level
 * @param i index of the line
 * @return none
 */
static void check_line(problems_t *p, const level_t *l, int i) {
  Vector2 center;
  int special = l->map.lines[i].special, tag = l->map.lines[i].tag;
  if (special < SP_NONE || special > SP_TELEPORT)
    add(p, "line %d: no special %d", i, special);
  if (needs_tag(special) && !level_tag_center(l, tag, &center))
    add(p, "line %d: no sector has tag %d", i, tag);
}

/**
 * @brief Whether a line with a special exists
 *
 * @param m map
 * @param special special number
 * @return true when there is at least one
 */
static bool has_line(const tiled_map_t *m, int special) {
  for (int i = 0; i < m->line_count; ++i)
    if (m->lines[i].special == special)
      return true;
  return false;
}

/**
 * @brief Whether a thing with a type exists
 *
 * @param m map
 * @param type type
 * @return true when there is at least one
 */
static bool has_thing(const tiled_map_t *m, const char *type) {
  for (int i = 0; i < m->thing_count; ++i)
    if (strcmp(m->things[i].type, type) == 0)
      return true;
  return false;
}

/**
 * @brief Check that every colored door has its key
 *
 * @param p problems
 * @param m map
 * @return none
 */
static void check_keys(problems_t *p, const tiled_map_t *m) {
  const char *keys[] = {"key_red", "key_blue", "key_yellow"};
  for (int i = 0; i < 3; ++i)
    if (has_line(m, SP_DOOR_RED + i) && !has_thing(m, keys[i]))
      add(p, "a door needs %s, but the map has none", keys[i]);
}

/**
 * @brief Check that the level can be finished and nothing was lost
 *
 * @param p problems
 * @param m map
 * @return none
 */
static void check_goal(problems_t *p, const tiled_map_t *m) {
  check_keys(p, m);
  if (!has_line(m, SP_EXIT))
    add(p, "no line has special %d, the exit", SP_EXIT);
  if (m->dropped > 0)
    add(p, "%d objects did not fit", m->dropped);
}

bool map_check(problems_t *p, const level_t *l) {
  p->count = 0;
  for (int i = 0; i < l->map.thing_count; ++i)
    check_thing(p, &l->map.things[i], level_view(l));
  for (int i = 0; i < l->map.line_count; ++i)
    check_line(p, l, i);
  return check_goal(p, &l->map), p->count == 0;
}

/**
 * @brief Print the size of a map and its problems
 *
 * @param m map
 * @param p problems
 * @return none
 */
static void print_map(const tiled_map_t *m, const problems_t *p) {
  printf("  %d x %d cells, %d sectors, %d things, %d lines\n", m->width,
         m->height, m->def_count - 1, m->thing_count, m->line_count);
  for (int i = 0; i < p->count && i < PROBLEM_MAX; ++i)
    printf("  problem: %s\n", p->text[i]);
  if (p->count == 0)
    printf("  ok\n");
}

bool map_file(const char *path) {
  static level_t level;
  static problems_t problems;
  bool loaded = level_load(&level, path);
  printf("%s: %s\n", path, tiled_error_name(level.map.error));
  bool ok = loaded && map_check(&problems, &level);
  return loaded ? (print_map(&level.map, &problems), ok) : false;
}
