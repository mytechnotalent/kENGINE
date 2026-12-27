/**
 * @file campaign_test.c
 * @brief Tests for the tables, the level module and all six maps
 * @author Kevin Thomas
 * @date December 26, 2026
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

#include "campaign.h"
#include "defs.h"
#include "level.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

// Tolerance for float comparisons.
#define EPS 0.001f
// Body used by the player in later lessons.
#define RADIUS 0.3f
#define TALL 1.7f

// Level under test.
static level_t lv;
// Cells the solver has reached, and the keys it holds.
static bool seen[MAP_MAX];
static bool keys[3];

/**
 * @brief Load one level of the campaign and insist that it works
 *
 * @param i place in the campaign, from 0
 * @return none
 */
static void load(int i) { assert(level_load(&lv, CAMPAIGN[i].file)); }

/**
 * @brief Count the things of one kind
 *
 * @param k kind
 * @return number of things
 */
static int count_kind(kind_t k) {
  int n = 0;
  for (int i = 0; i < lv.map.thing_count; ++i)
    n += kind_find(lv.map.things[i].type) == k;
  return n;
}

/**
 * @brief Count the lines with one action
 *
 * @param special action
 * @return number of lines
 */
static int count_lines(int special) {
  int n = 0;
  for (int i = 0; i < lv.map.line_count; ++i)
    n += lv.map.lines[i].special == special;
  return n;
}

/**
 * @brief Every kind that has a type name is found by that name
 *
 * @param none
 * @return none
 */
static void test_kinds(void) {
  for (int k = K_NONE + 1; k < K_COUNT; ++k)
    assert(KINDS[k].type == NULL || kind_find(KINDS[k].type) == (kind_t)k);
  assert(kind_find("enemy_dragon") == K_NONE);
}

/**
 * @brief Enemies, items and the rest do not overlap
 *
 * @param none
 * @return none
 */
static void test_groups(void) {
  assert(kind_is_enemy(K_GRUNT) && kind_is_enemy(K_BOSS));
  assert(!kind_is_enemy(K_MEDKIT) && !kind_is_enemy(K_NONE));
  assert(kind_is_item(K_MEDKIT) && kind_is_item(K_KEY_YELLOW));
  assert(!kind_is_item(K_FIREBALL) && !kind_is_item(K_BOSS));
}

/**
 * @brief Every level has a name, an idea and a par time
 *
 * @param none
 * @return none
 */
static void test_table(void) {
  for (int i = 0; i < CAMPAIGN_COUNT; ++i) {
    assert(CAMPAIGN[i].name[0] != 0 && CAMPAIGN[i].idea[0] != 0);
    assert(CAMPAIGN[i].par > 0);
  }
}

/**
 * @brief Whether the game knows the type of a thing
 *
 * @param t thing
 * @return true for the start and every kind
 */
static bool known(const thing_t *t) {
  return strcmp(t->type, "player_start") == 0 || kind_find(t->type) != K_NONE;
}

/**
 * @brief The loaded map is complete, and every thing in it is known
 *
 * @param none
 * @return none
 */
static void check_map(void) {
  assert(lv.map.has_spawn && lv.map.dropped == 0);
  assert(count_lines(SP_EXIT) == 1);
  for (int t = 0; t < lv.map.thing_count; ++t)
    assert(known(&lv.map.things[t]));
}

/**
 * @brief Every map of the campaign loads complete
 *
 * @param none
 * @return none
 */
static void test_maps_load(void) {
  for (int i = 0; i < CAMPAIGN_COUNT; ++i)
    load(i), check_map();
}

/**
 * @brief Whether one color of the loaded map has a lock and one key, or neither
 *
 * @param k color, 0 to 2
 * @return true when it fits
 */
static bool key_fits(int k) {
  int doors = count_lines(SP_DOOR_RED + k);
  return count_kind((kind_t)(K_KEY_RED + k)) == (doors > 0 ? 1 : 0);
}

/**
 * @brief A locked door has exactly one key, and no key is useless
 *
 * @param none
 * @return none
 */
static void test_key_for_every_lock(void) {
  for (int i = 0; i < CAMPAIGN_COUNT; ++i) {
    load(i);
    assert(key_fits(0) && key_fits(1) && key_fits(2));
  }
}

/**
 * @brief Only the last level has a boss
 *
 * @param none
 * @return none
 */
static void test_boss_is_last(void) {
  for (int i = 0; i < CAMPAIGN_COUNT; ++i) {
    load(i);
    assert(count_kind(K_BOSS) == (i == CAMPAIGN_COUNT - 1 ? 1 : 0));
  }
}

/**
 * @brief First door or lift line that works on a tag
 *
 * @param tag sector tag
 * @return action, SP_NONE when there is none
 */
static int action_of(int tag) {
  for (int i = 0; i < lv.map.line_count; ++i)
    if (tag != 0 && lv.map.lines[i].tag == tag &&
        lv.map.lines[i].special != SP_TELEPORT)
      return lv.map.lines[i].special;
  return SP_NONE;
}

/**
 * @brief Whether an action belongs to a door the solver has no key for
 *
 * @param action line action
 * @return true for a locked door
 */
static bool is_shut(int action) {
  int key = action - SP_DOOR_RED;
  return key >= 0 && key < 3 && !keys[key];
}

/**
 * @brief Whether the solver may walk from one cell to its neighbor
 *
 * @param a cell index
 * @param b neighbor cell index
 * @return false for walls, locked doors and high ledges without a lift
 */
static bool can_go(int a, int b) {
  sector_def_t x = lv.map.defs[lv.map.cells[a]];
  sector_def_t y = lv.map.defs[lv.map.cells[b]];
  int do_a = action_of(x.tag), do_b = action_of(y.tag);
  bool lift = do_a == SP_LIFT || do_b == SP_LIFT;
  bool step = lift || y.floor - x.floor <= STEP_UP;
  return lv.map.cells[b] != 0 && !is_shut(do_b) && step;
}

/**
 * @brief Mark a cell
 *
 * @param cell cell index
 * @return true when it was not marked before
 */
static bool mark(int cell) {
  bool fresh = !seen[cell];
  seen[cell] = true;
  return fresh;
}

/**
 * @brief Mark the neighbors of one reached cell
 *
 * @param cell cell index, never on the border of the map
 * @return true when a new cell was reached
 */
static bool grow(int cell) {
  const int around[4] = {1, -1, lv.map.width, -lv.map.width};
  bool any = false;
  for (int d = 0; d < 4; ++d)
    any |= can_go(cell, cell + around[d]) && mark(cell + around[d]);
  return any;
}

/**
 * @brief Pick up a key when its cell was reached
 *
 * @param t thing
 * @return true when the key is new
 */
static bool grab(const thing_t *t) {
  int key = (int)kind_find(t->type) - K_KEY_RED;
  if (key < 0 || key > 2 || keys[key] || !seen[t->y * lv.map.width + t->x])
    return false;
  return keys[key] = true;
}

/**
 * @brief Cell under the middle of a line
 *
 * @param l line
 * @return cell index
 */
static int line_cell(const linedef_t *l) {
  int x = (int)((l->a.x + l->b.x) / 2.0f), y = (int)((l->a.y + l->b.y) / 2.0f);
  return y * lv.map.width + x;
}

/**
 * @brief The floor under every exit is the metal plate, so it can be seen
 *
 * @param none
 * @return none
 */
static void test_exit_plate(void) {
  for (int i = 0; i < CAMPAIGN_COUNT; ++i) {
    load(i);
    for (int k = 0; k < lv.map.line_count; ++k)
      assert(lv.map.lines[k].special != SP_EXIT ||
             lv.map.floors[line_cell(&lv.map.lines[k])] == 13);
  }
}

/**
 * @brief Go through a teleporter that was reached
 *
 * @param l line
 * @return true when a new cell was reached
 */
static bool warp(const linedef_t *l) {
  Vector2 to;
  if (l->special != SP_TELEPORT || !seen[line_cell(l)])
    return false;
  assert(level_tag_center(&lv, l->tag, &to));
  return mark((int)to.y * lv.map.width + (int)to.x);
}

/**
 * @brief Take the reached keys and teleporters
 *
 * @param none
 * @return true when something new was reached
 */
static bool solve_things(void) {
  bool any = false;
  for (int i = 0; i < lv.map.thing_count; ++i)
    any |= grab(&lv.map.things[i]);
  for (int i = 0; i < lv.map.line_count; ++i)
    any |= warp(&lv.map.lines[i]);
  return any;
}

/**
 * @brief One round of the solver over all cells, things and lines
 *
 * @param none
 * @return true when something new was reached
 */
static bool solve_round(void) {
  bool any = false;
  for (int i = 0; i < lv.map.width * lv.map.height; ++i)
    any |= seen[i] && grow(i);
  return solve_things() || any;
}

/**
 * @brief Walk everywhere a player could walk, starting at the spawn
 *
 * @param none
 * @return none
 */
static void solve(void) {
  memset(seen, 0, sizeof(seen)), memset(keys, 0, sizeof(keys));
  mark((int)lv.map.spawn.y * lv.map.width + (int)lv.map.spawn.x);
  while (solve_round())
    ;
}

/**
 * @brief Every open cell of every level can be reached
 *
 * This includes the exit, every key, every item and every secret room.
 *
 * @param none
 * @return none
 */
static void test_solvable(void) {
  for (int i = 0; i < CAMPAIGN_COUNT; ++i) {
    load(i), solve();
    for (int c = 0; c < lv.map.width * lv.map.height; ++c)
      assert(seen[c] == (lv.map.cells[c] != 0));
  }
}

/**
 * @brief A missing file is an error, not a crash
 *
 * @param none
 * @return none
 */
static void test_missing_map(void) {
  assert(!level_load(&lv, "assets/maps/level9.json"));
  assert(lv.map.error == TILED_JSON);
}

/**
 * @brief The floor under a body is the highest one it touches
 *
 * @param none
 * @return none
 */
static void test_floor(void) {
  load(0);
  assert(level_floor(&lv, (Vector2){15.5f, 3.5f}, RADIUS) == 0.0f);
  assert(level_floor(&lv, (Vector2){16.8f, 3.5f}, RADIUS) == 0.5f);
  assert(level_floor(&lv, (Vector2){17.8f, 3.5f}, RADIUS) == 1.0f);
}

/**
 * @brief Whether a body of the player's size can stand at a point at height 0
 *
 * @param x position to the right
 * @param y position downward
 * @return true when it fits
 */
static bool stands(float x, float y) {
  return level_fits(&lv, (Vector2){x, y}, 0.0f, RADIUS, TALL);
}

/**
 * @brief A body needs room beside it, above it and at most one step up
 *
 * @param none
 * @return none
 */
static void test_fits(void) {
  load(0);
  assert(stands(2.5f, 16.5f) && !stands(1.2f, 16.5f));
  assert(stands(16.8f, 3.5f) && !stands(17.8f, 3.5f));
  assert(!stands(15.5f, 9.5f));
  assert(!level_fits(&lv, (Vector2){2.5f, 16.5f}, 0, RADIUS, 3.1f));
}

/**
 * @brief A blocked axis stops, the other one slides on
 *
 * @param none
 * @return none
 */
static void test_slide(void) {
  load(0);
  Vector2 from = {1.35f, 16.0f}, move = {-0.1f, 0.1f};
  Vector2 to = level_slide(&lv, from, move, 0, RADIUS, TALL);
  assert(to.x == from.x && fabsf(to.y - 16.1f) < EPS);
}

/**
 * @brief A ray stops at the closed door
 *
 * @param none
 * @return none
 */
static void test_trace(void) {
  load(0);
  float d = level_trace(&lv, (Vector3){15.5f, 1.5f, 11.5f}, (Vector3){0, 0, -1},
                        40.0f);
  assert(d >= 1.5f && d <= 1.6f);
}

/**
 * @brief A closed door hides what is behind it, an open one does not
 *
 * @param none
 * @return none
 */
static void test_sees(void) {
  load(0);
  Vector3 eye = {15.5f, 1.5f, 11.5f}, behind = {15.5f, 1.5f, 8.5f};
  assert(!level_sees(&lv, eye, behind));
  lv.live[lv.map.cells[9 * lv.map.width + 15]].ceil = 3.0f;
  assert(level_sees(&lv, eye, behind));
}

/**
 * @brief A movement finds the lines it crosses, one after the other
 *
 * @param none
 * @return none
 */
static void test_crossed(void) {
  load(0);
  Vector2 a = {15.5f, 10.5f}, b = {15.5f, 8.5f};
  int first = level_crossed(&lv, a, b, 0);
  int second = level_crossed(&lv, a, b, first + 1);
  assert(first >= 0 && second > first);
  assert(level_crossed(&lv, a, b, second + 1) == -1);
}

/**
 * @brief The first look goes along the longest free view
 *
 * @param none
 * @return none
 */
static void test_start_yaw(void) {
  load(0);
  assert(fabsf(level_start_yaw(&lv) - PI / 2.0f) < EPS);
}

// Every test, in the order they run.
static void (*const TESTS[])(void) = {test_kinds,
                                      test_groups,
                                      test_table,
                                      test_maps_load,
                                      test_key_for_every_lock,
                                      test_boss_is_last,
                                      test_solvable,
                                      test_exit_plate,
                                      test_missing_map,
                                      test_floor,
                                      test_fits,
                                      test_slide,
                                      test_trace,
                                      test_sees,
                                      test_crossed,
                                      test_start_yaw};

/**
 * @brief Run every test
 *
 * @param none
 * @return 0 when all pass
 */
int main(void) {
  for (size_t i = 0; i < sizeof(TESTS) / sizeof(TESTS[0]); ++i)
    TESTS[i]();
  puts("campaign: all tests passed");
  return 0;
}
