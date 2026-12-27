/**
 * @file entities.h
 * @brief Header for spawning map things as entities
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

#ifndef ENTITIES_H
#define ENTITIES_H

#include "ecs.h"
#include "tiledmap.h"

// Hit points given to spawned enemies.
#define ENEMY_HP 20

/**
 * @brief Kinds of thing
 */
typedef enum {
  KIND_UNKNOWN, // Not spawnable.
  KIND_ENEMY,   // enemy_ prefix.
  KIND_ITEM,    // item_ prefix.
  KIND_LIGHT,   // light_ prefix.
  KIND_COUNT,   // Number of kinds.
} thing_kind_t;

/**
 * @brief Classify a thing type by its prefix
 *
 * @param type type string, may be NULL
 * @return kind
 */
thing_kind_t thing_kind(const char *type);

/**
 * @brief Component mask for a kind
 *
 * @param k kind
 * @return mask
 */
unsigned kind_mask(thing_kind_t k);

/**
 * @brief Spawn every recognizable thing as an entity
 *
 * Enemies get position and health, items and lights get position.
 *
 * @param w world
 * @param m map
 * @return number spawned
 */
int spawn_things(world_t *w, const tiled_map_t *m);

/**
 * @brief Display name of a kind
 *
 * @param k kind
 * @return name, or "?" when out of range
 */
const char *thing_kind_name(thing_kind_t k);

#endif // ENTITIES_H
