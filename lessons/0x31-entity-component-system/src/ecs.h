/**
 * @file ecs.h
 * @brief Header for the entity world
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

#ifndef ECS_H
#define ECS_H

#include "raylib.h"
#include <stdbool.h>

// Maximum entities at once.
#define ECS_MAX 256

// Component bits.
#define COMP_POS 1u
#define COMP_VEL 2u
#define COMP_HP 4u

/**
 * @brief An entity handle: a slot and the generation it had
 */
typedef struct {
  int index;      // Slot index.
  int generation; // Validity stamp.
} entity_t;

/**
 * @brief Component data for one slot
 */
typedef struct {
  Vector2 pos;    // Position.
  Vector2 vel;    // Velocity.
  int hp;         // Health.
  unsigned mask;  // Components present.
  int generation; // Validity stamp.
} slot_t;

/**
 * @brief All entities and their component data
 */
typedef struct {
  slot_t slots[ECS_MAX];  // Data per slot.
  bool alive[ECS_MAX];    // Slot in use.
  int free_list[ECS_MAX]; // Recycled indices.
  int free_count;         // Recycled count.
  int live_count;         // Live entities.
  int next;               // First never-used index.
} world_t;

/**
 * @brief Axis-aligned bounds for culling
 */
typedef struct {
  float min_x, min_y; // Lower corner.
  float max_x, max_y; // Upper corner.
} bounds_t;

/**
 * @brief Empty the world
 *
 * @param w world
 * @return none
 */
void world_init(world_t *w);

/**
 * @brief Create an entity, reusing a slot when possible
 *
 * @param w world
 * @return handle, or {-1, -1} when full
 */
entity_t world_spawn(world_t *w);

/**
 * @brief Whether a handle still refers to a live entity
 *
 * @param w world
 * @param e handle
 * @return true when alive and matching generation
 */
bool world_alive(const world_t *w, entity_t e);

/**
 * @brief Destroy an entity, invalidating its handles
 *
 * @param w world
 * @param e handle
 * @return none
 */
void world_destroy(world_t *w, entity_t e);

/**
 * @brief Component data for a live entity
 *
 * @param w world
 * @param e handle
 * @return slot, or NULL when stale
 */
slot_t *world_get(world_t *w, entity_t e);

/**
 * @brief Add components to an entity
 *
 * @param w world
 * @param e handle
 * @param mask bits to add
 * @return false when the handle is stale
 */
bool world_add(world_t *w, entity_t e, unsigned mask);

/**
 * @brief Whether an entity has all the components in a mask
 *
 * @param w world
 * @param e handle
 * @param mask wanted bits
 * @return true when all are present
 */
bool world_has(const world_t *w, entity_t e, unsigned mask);

/**
 * @brief Move every entity that has position and velocity
 *
 * @param w world
 * @param dt seconds since the last frame
 * @return none
 */
void system_move(world_t *w, float dt);

/**
 * @brief Destroy every entity outside the bounds
 *
 * @param w world
 * @param b bounds
 * @return none
 */
void system_cull(world_t *w, const bounds_t *b);

#endif // ECS_H
