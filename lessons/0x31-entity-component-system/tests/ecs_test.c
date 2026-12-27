/**
 * @file ecs_test.c
 * @brief Tests for the entity world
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
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS
 * IN THE SOFTWARE.
 */

#include "ecs.h"
#include <assert.h>
#include <stddef.h>
#include <string.h>

/**
 * @brief Init clears a world full of leftover bytes
 *
 * @param none
 * @return none
 */
static void test_init(void) {
  static world_t w;
  memset(&w, 0x5A, sizeof(w));
  world_init(&w);
  assert(w.live_count == 0 && w.free_count == 0 && w.next == 0);
  assert(!w.alive[7] && w.slots[7].generation == 0);
  assert(world_spawn(&w).index == 0);
}

/**
 * @brief A spawned entity is alive
 *
 * @param none
 * @return none
 */
static void test_spawn(void) {
  world_t w = {0};
  world_init(&w);
  entity_t e = world_spawn(&w);
  assert(world_alive(&w, e));
  assert(w.live_count == 1);
}

/**
 * @brief Destroy invalidates the handle
 *
 * @param none
 * @return none
 */
static void test_destroy(void) {
  world_t w = {0};
  entity_t e = world_spawn(&w);
  world_destroy(&w, e);
  assert(!world_alive(&w, e));
  assert(world_get(&w, e) == NULL);
}

/**
 * @brief A reused slot gets a new generation and old handles die
 *
 * @param none
 * @return none
 */
static void test_reuse(void) {
  world_t w = {0};
  entity_t old = world_spawn(&w);
  world_destroy(&w, old);
  entity_t fresh = world_spawn(&w);
  assert(fresh.index == old.index && fresh.generation != old.generation);
  assert(!world_alive(&w, old) && world_alive(&w, fresh));
}

/**
 * @brief Destroying twice changes nothing
 *
 * @param none
 * @return none
 */
static void test_double_destroy(void) {
  world_t w = {0};
  entity_t e = world_spawn(&w);
  world_destroy(&w, e);
  world_destroy(&w, e);
  assert(w.live_count == 0 && w.free_count == 1);
}

/**
 * @brief Spawning stops at ECS_MAX
 *
 * @param none
 * @return none
 */
static void test_capacity(void) {
  world_t w = {0};
  for (int i = 0; i < ECS_MAX; ++i)
    assert(world_spawn(&w).index == i);
  assert(world_spawn(&w).index == -1);
}

/**
 * @brief Components are added and queried as a mask
 *
 * @param none
 * @return none
 */
static void test_components(void) {
  world_t w = {0};
  entity_t e = world_spawn(&w);
  assert(world_add(&w, e, COMP_POS | COMP_HP));
  assert(world_has(&w, e, COMP_POS) && !world_has(&w, e, COMP_VEL));
}

/**
 * @brief Only entities with position and velocity move
 *
 * @param none
 * @return none
 */
static void test_move(void) {
  world_t w = {0};
  entity_t a = world_spawn(&w), b = world_spawn(&w);
  world_add(&w, a, COMP_POS | COMP_VEL), world_add(&w, b, COMP_POS);
  world_get(&w, a)->vel = (Vector2){10, 0};
  system_move(&w, 0.5f);
  assert(world_get(&w, a)->pos.x == 5.0f && world_get(&w, b)->pos.x == 0.0f);
}

/**
 * @brief Entities outside the bounds are destroyed
 *
 * @param none
 * @return none
 */
static void test_cull(void) {
  world_t w = {0};
  entity_t a = world_spawn(&w), b = world_spawn(&w);
  world_add(&w, a, COMP_POS), world_add(&w, b, COMP_POS);
  world_get(&w, a)->pos = (Vector2){500, 500};
  system_cull(&w, &(bounds_t){0, 0, 100, 100});
  assert(!world_alive(&w, a) && world_alive(&w, b));
}

/**
 * @brief Spawn one entity far outside the test bounds and destroy it
 *
 * @param w world
 * @return none
 */
static void leave_dirty_slot(world_t *w) {
  entity_t e = world_spawn(w);
  world_add(w, e, COMP_POS | COMP_HP);
  world_get(w, e)->pos = (Vector2){500, 500};
  world_get(w, e)->hp = 7;
  world_destroy(w, e);
}

/**
 * @brief A recycled slot starts with clean data
 *
 * @param none
 * @return none
 */
static void test_reuse_clean(void) {
  world_t w = {0};
  leave_dirty_slot(&w);
  slot_t *s = world_get(&w, world_spawn(&w));
  assert(s->hp == 0 && s->pos.x == 0.0f && s->mask == 0);
}

/**
 * @brief An entity without a position is never culled
 *
 * @param none
 * @return none
 */
static void test_cull_needs_pos(void) {
  world_t w = {0};
  entity_t e = world_spawn(&w);
  world_add(&w, e, COMP_HP);
  world_get(&w, e)->pos = (Vector2){500, 500};
  system_cull(&w, &(bounds_t){0, 0, 100, 100});
  assert(world_alive(&w, e));
}

int main(void) {
  test_init(), test_spawn(), test_destroy();
  test_reuse(), test_reuse_clean();
  test_double_destroy(), test_capacity(), test_components();
  test_move(), test_cull(), test_cull_needs_pos();
  return 0;
}
