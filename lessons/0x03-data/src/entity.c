/**
 * @file entity.c
 * @brief The entity array: spawn, update, bounce and draw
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

#include "entity.h"
#include "raylib.h"
#include "raymath.h"
#include <stddef.h>

// Entity square size in pixels.
#define ENTITY_SIZE 16.0f

// Colors cycled through as entities spawn.
static const Color palette[] = {MAROON, DARKGREEN, DARKBLUE, DARKPURPLE};
// Live entities, used from 0 to count - 1.
static entity_t entities[MAX_ENTITIES];
// Number of live entities.
static int count;

void entity_reset(void) { count = 0; }

void entity_spawn(Vector2 pos) {
  if (count >= MAX_ENTITIES)
    return;
  float dir = count % 2 ? -1.0f : 1.0f;
  entities[count] = (entity_t){pos, {120.0f * dir, 90.0f}, palette[count % 4]};
  ++count;
}

/**
 * @brief Bounce one axis and keep it inside its range
 *
 * @param pos position on the axis
 * @param vel velocity on the axis
 * @param min smallest allowed position
 * @param max largest allowed position
 * @return none
 */
static void entity_bounce_axis(float *pos, float *vel, float min, float max) {
  if (*pos < min || *pos > max) {
    *pos = Clamp(*pos, min, max);
    *vel = -*vel;
  }
}

/**
 * @brief Reverse a velocity when a square hits the bounds
 *
 * @param e entity
 * @param bounds rectangle to stay inside
 * @return none
 */
static void entity_bounce(entity_t *e, Rectangle bounds) {
  float half = ENTITY_SIZE / 2.0f;
  float min_x = bounds.x + half, max_x = bounds.x + bounds.width - half;
  float min_y = bounds.y + half, max_y = bounds.y + bounds.height - half;
  entity_bounce_axis(&e->pos.x, &e->vel.x, min_x, max_x);
  entity_bounce_axis(&e->pos.y, &e->vel.y, min_y, max_y);
}

void entity_update(float dt, Rectangle bounds) {
  for (int i = 0; i < count; ++i) {
    entities[i].pos.x += entities[i].vel.x * dt;
    entities[i].pos.y += entities[i].vel.y * dt;
    entity_bounce(&entities[i], bounds);
  }
}

/**
 * @brief Rectangle around one entity
 *
 * @param e entity
 * @return square in screen pixels
 */
static Rectangle entity_rect(const entity_t *e) {
  float half = ENTITY_SIZE / 2.0f;
  return (Rectangle){e->pos.x - half, e->pos.y - half, ENTITY_SIZE,
                     ENTITY_SIZE};
}

void entity_draw(void) {
  for (int i = 0; i < count; ++i)
    DrawRectangleRec(entity_rect(&entities[i]), entities[i].color);
}

int entity_count(void) { return count; }

const entity_t *entity_at(int i) {
  if (i < 0 || i >= count)
    return NULL;
  return &entities[i];
}
