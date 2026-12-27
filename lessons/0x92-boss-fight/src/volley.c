/**
 * @file volley.c
 * @brief The boss shots in flight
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

#include "volley.h"
#include "raymath.h"
#include <stddef.h>

void volley_init(volley_t *v) { *v = (volley_t){0}; }

/**
 * @brief A shot slot that is not flying
 *
 * @param v volley
 * @return slot, NULL when the pool is full
 */
static proj_t *free_shot(volley_t *v) {
  for (int i = 0; i < VOLLEY_MAX; ++i)
    if (!v->shots[i].alive)
      return &v->shots[i];
  return NULL;
}

/**
 * @brief Launch one shot in a direction
 *
 * @param v volley
 * @param from start point
 * @param dir unit direction
 * @return none
 */
static void launch(volley_t *v, Vector2 from, Vector2 dir) {
  proj_t *p = free_shot(v);
  Vector3 vel = {dir.x * VOLLEY_SPEED, dir.y * VOLLEY_SPEED, 0};
  if (p)
    proj_init(p, (Vector3){from.x, from.y, 0}, vel);
}

void volley_fire(volley_t *v, Vector2 from, Vector2 at, int count) {
  Vector2 dir = Vector2Normalize(Vector2Subtract(at, from));
  float first = -VOLLEY_GAP * (float)(count - 1) / 2.0f;
  for (int i = 0; i < count; ++i)
    launch(v, from, Vector2Rotate(dir, first + VOLLEY_GAP * (float)i));
}

/**
 * @brief The player as a box for the sweep
 *
 * @param p player position
 * @return box
 */
static hs_box_t body(Vector2 p) {
  float r = VOLLEY_BODY;
  return (hs_box_t){{p.x - r, p.y - r, -1}, {p.x + r, p.y + r, 1}, 0};
}

/**
 * @brief Fly one shot against a box
 *
 * @param p shot
 * @param box box to hit
 * @param dt seconds
 * @return true when it hit
 */
static bool fly(proj_t *p, const hs_box_t *box, float dt) {
  proj_world_t world = {box, 1, {0, 0, 0}};
  hs_hit_t hit;
  return proj_update(p, dt, &world, &hit);
}

int volley_update(volley_t *v, Vector2 player, float dt) {
  hs_box_t box = body(player);
  int hits = 0;
  for (int i = 0; i < VOLLEY_MAX; ++i)
    hits += fly(&v->shots[i], &box, dt);
  return hits;
}
