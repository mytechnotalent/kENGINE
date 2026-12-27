/**
 * @file entities_test.c
 * @brief Tests for spawning map things as entities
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

#include "ecs.h"
#include "entities.h"
#include "tiledmap.h"
#include <assert.h>
#include <string.h>

// Four things: two enemies, one item, one spawn.
static const thing_t THINGS[] = {{1, 1, "enemy_imp"},
                                 {2, 2, "item_shotgun"},
                                 {3, 3, "player_start"},
                                 {4, 4, "enemy_demon"}};

/**
 * @brief Four things: two enemies, one item, one spawn
 *
 * @param none
 * @return map
 */
static tiled_map_t make_map(void) {
  tiled_map_t m = {0};
  m.width = 8, m.height = 6, m.thing_count = 4;
  memcpy(m.things, THINGS, sizeof THINGS);
  return m;
}

/**
 * @brief Type prefixes classify things
 *
 * @param none
 * @return none
 */
static void test_kinds(void) {
  assert(thing_kind("enemy_imp") == KIND_ENEMY);
  assert(thing_kind("item_shotgun") == KIND_ITEM);
  assert(thing_kind("light_torch") == KIND_LIGHT);
  assert(thing_kind("player_start") == KIND_UNKNOWN);
  assert(thing_kind(NULL) == KIND_UNKNOWN);
}

/**
 * @brief Enemies get health, items do not
 *
 * @param none
 * @return none
 */
static void test_masks(void) {
  assert((kind_mask(KIND_ENEMY) & COMP_HP) != 0u);
  assert(kind_mask(KIND_ITEM) == COMP_POS);
}

/**
 * @brief Only recognizable things spawn
 *
 * @param none
 * @return none
 */
static void test_spawn(void) {
  world_t w;
  tiled_map_t m = make_map();
  world_init(&w);
  assert(spawn_things(&w, &m) == 3);
  assert(w.live_count == 3);
}

/**
 * @brief Spawned entities have positions and health
 *
 * @param none
 * @return none
 */
static void test_data(void) {
  world_t w;
  tiled_map_t m = make_map();
  world_init(&w);
  spawn_things(&w, &m);
  assert(w.slots[0].pos.x == 1.5f && w.slots[0].hp == ENEMY_HP);
  assert(w.slots[1].hp == 0);
}

/**
 * @brief A full world spawns nothing
 *
 * @param none
 * @return none
 */
static void test_full(void) {
  world_t w;
  tiled_map_t m = make_map();
  world_init(&w);
  for (int i = 0; i < ECS_MAX; ++i)
    world_spawn(&w);
  assert(spawn_things(&w, &m) == 0);
}

/**
 * @brief Names are bounded
 *
 * @param none
 * @return none
 */
static void test_names(void) {
  assert(thing_kind_name(KIND_ENEMY)[0] == 'e');
  assert(thing_kind_name((thing_kind_t)99)[0] == '?');
}

int main(void) {
  test_kinds(), test_masks(), test_spawn();
  test_data(), test_full(), test_names();
  return 0;
}
