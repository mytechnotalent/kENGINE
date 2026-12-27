/**
 * @file entity.h
 * @brief Header for the entity array: spawn, update and draw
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

#ifndef ENTITY_H
#define ENTITY_H

#include "raylib.h"

// Maximum number of live entities.
#define MAX_ENTITIES 64

/**
 * @brief One moving square
 */
typedef struct {
  Vector2 pos; // Center in screen pixels.
  Vector2 vel; // Velocity in pixels per second.
  Color color; // Fill color.
} entity_t;

/**
 * @brief Remove every entity
 *
 * @param none
 * @return none
 */
void entity_reset(void);

/**
 * @brief Add one entity at a position
 *
 * @param pos center in screen pixels
 * @return none
 */
void entity_spawn(Vector2 pos);

/**
 * @brief Move and bounce every entity
 *
 * @param dt seconds since the last frame
 * @param bounds rectangle to stay inside
 * @return none
 */
void entity_update(float dt, Rectangle bounds);

/**
 * @brief Draw every entity
 *
 * @param none
 * @return none
 */
void entity_draw(void);

/**
 * @brief Number of live entities
 *
 * @param none
 * @return count
 */
int entity_count(void);

/**
 * @brief Read-only access to one entity
 *
 * @param i index
 * @return entity, or NULL when i is out of range
 */
const entity_t *entity_at(int i);

#endif // ENTITY_H
