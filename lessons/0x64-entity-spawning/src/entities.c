/**
 * @file entities.c
 * @brief Spawning map things as entities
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

#include "entities.h"
#include <stddef.h>
#include <string.h>

// Names by kind.
static const char *NAMES[] = {"unknown", "enemy", "item", "light"};

// Prefixes by kind, in order.
static const char *PREFIXES[] = {"enemy_", "item_", "light_"};
static const thing_kind_t PREFIX_KINDS[] = {KIND_ENEMY, KIND_ITEM, KIND_LIGHT};

thing_kind_t thing_kind(const char *type) {
  if (type == NULL)
    return KIND_UNKNOWN;
  for (int i = 0; i < 3; ++i)
    if (strncmp(type, PREFIXES[i], strlen(PREFIXES[i])) == 0)
      return PREFIX_KINDS[i];
  return KIND_UNKNOWN;
}

unsigned kind_mask(thing_kind_t k) {
  if (k == KIND_ENEMY)
    return COMP_POS | COMP_HP;
  return COMP_POS;
}

/**
 * @brief Fill the spawned entity's data
 *
 * @param w world
 * @param e entity
 * @param t thing
 * @param k kind
 * @return none
 */
static void fill_slot(world_t *w, entity_t e, const thing_t *t,
                      thing_kind_t k) {
  slot_t *s = world_get(w, e);
  s->pos = (Vector2){(float)t->x + 0.5f, (float)t->y + 0.5f};
  s->hp = k == KIND_ENEMY ? ENEMY_HP : 0;
}

/**
 * @brief Spawn and register an entity for a kind
 *
 * @param w world
 * @param k kind
 * @return entity, index -1 when it does not fit
 */
static entity_t add_entity(world_t *w, thing_kind_t k) {
  entity_t e = world_spawn(w);
  if (e.index < 0 || !world_add(w, e, kind_mask(k)))
    return (entity_t){.index = -1};
  return e;
}

/**
 * @brief Spawn one thing
 *
 * @param w world
 * @param t thing
 * @return true when spawned
 */
static bool spawn_one(world_t *w, const thing_t *t) {
  thing_kind_t k = thing_kind(t->type);
  entity_t e = k == KIND_UNKNOWN ? (entity_t){.index = -1} : add_entity(w, k);
  if (e.index < 0)
    return false;
  fill_slot(w, e, t, k);
  return true;
}

int spawn_things(world_t *w, const tiled_map_t *m) {
  int n = 0;
  for (int i = 0; i < m->thing_count; ++i)
    n += spawn_one(w, &m->things[i]);
  return n;
}

const char *thing_kind_name(thing_kind_t k) {
  if (k < 0 || k >= KIND_COUNT)
    return "?";
  return NAMES[k];
}
