/**
 * @file ecs.c
 * @brief The entity world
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
#include <stddef.h>
#include <string.h>

void world_init(world_t *w) { memset(w, 0, sizeof(*w)); }

/**
 * @brief Take a recycled slot, or the first never-used one
 *
 * @param w world
 * @return slot index, or -1 when full
 */
static int take_slot(world_t *w) {
  if (w->free_count > 0)
    return w->free_list[--w->free_count];
  return w->next < ECS_MAX ? w->next++ : -1;
}

entity_t world_spawn(world_t *w) {
  int i = take_slot(w);
  if (i < 0)
    return (entity_t){-1, -1};
  w->slots[i] = (slot_t){.generation = w->slots[i].generation};
  w->alive[i] = true, ++w->live_count;
  return (entity_t){i, w->slots[i].generation};
}

bool world_alive(const world_t *w, entity_t e) {
  return e.index >= 0 && e.index < ECS_MAX && w->alive[e.index] &&
         w->slots[e.index].generation == e.generation;
}

void world_destroy(world_t *w, entity_t e) {
  if (!world_alive(w, e))
    return;
  w->alive[e.index] = false;
  ++w->slots[e.index].generation;
  w->free_list[w->free_count++] = e.index;
  --w->live_count;
}

slot_t *world_get(world_t *w, entity_t e) {
  if (!world_alive(w, e))
    return NULL;
  return &w->slots[e.index];
}

bool world_add(world_t *w, entity_t e, unsigned mask) {
  slot_t *s = world_get(w, e);
  if (s == NULL)
    return false;
  s->mask |= mask;
  return true;
}

bool world_has(const world_t *w, entity_t e, unsigned mask) {
  if (!world_alive(w, e))
    return false;
  return (w->slots[e.index].mask & mask) == mask;
}

/**
 * @brief Whether a slot has position and velocity
 *
 * @param s slot
 * @return true when both are present
 */
static bool has_motion(const slot_t *s) {
  return (s->mask & (COMP_POS | COMP_VEL)) == (COMP_POS | COMP_VEL);
}

void system_move(world_t *w, float dt) {
  for (int i = 0; i < w->next; ++i)
    if (w->alive[i] && has_motion(&w->slots[i])) {
      w->slots[i].pos.x += w->slots[i].vel.x * dt;
      w->slots[i].pos.y += w->slots[i].vel.y * dt;
    }
}

/**
 * @brief Whether a slot has a position outside the bounds
 *
 * @param s slot
 * @param b bounds
 * @return true when it has a position and that position is outside
 */
static bool outside(const slot_t *s, const bounds_t *b) {
  if (!(s->mask & COMP_POS))
    return false;
  return s->pos.x < b->min_x || s->pos.y < b->min_y || s->pos.x > b->max_x ||
         s->pos.y > b->max_y;
}

void system_cull(world_t *w, const bounds_t *b) {
  for (int i = 0; i < w->next; ++i)
    if (w->alive[i] && outside(&w->slots[i], b))
      world_destroy(w, (entity_t){i, w->slots[i].generation});
}
