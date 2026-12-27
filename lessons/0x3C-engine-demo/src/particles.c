/**
 * @file particles.c
 * @brief The particle pool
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

#include "particles.h"
#include "raymath.h"
#include <math.h>
#include <string.h>

void pool_init(pool_t *p) { memset(p, 0, sizeof(*p)); }

/**
 * @brief Next free slot, searching round-robin
 *
 * @param p pool
 * @return slot index, or -1 when full
 */
static int find_slot(pool_t *p) {
  int i = p->cursor;
  for (int k = 0; k < PART_MAX; ++k)
    if (!p->items[(i + k) % PART_MAX].alive)
      return p->cursor = (i + k + 1) % PART_MAX, (i + k) % PART_MAX;
  return -1;
}

bool pool_spawn(pool_t *p, particle_t proto) {
  int i = find_slot(p);
  if (i < 0)
    return false;
  p->items[i] = proto, p->items[i].alive = true;
  ++p->live;
  return true;
}

/**
 * @brief Age and move one particle
 *
 * @param q particle
 * @param p pool it belongs to
 * @param dt seconds since the last frame
 * @param gravity acceleration
 * @param drag slowing rate per second, 0 for none
 * @return none
 */
static void step(particle_t *q, pool_t *p, float dt, Vector2 gravity,
                 float drag) {
  q->life -= dt;
  p->live -= !(q->alive = q->life > 0.0f);
  q->vel = Vector2Scale(Vector2Add(q->vel, Vector2Scale(gravity, dt)),
                        expf(-drag * dt));
  q->pos = Vector2Add(q->pos, Vector2Scale(q->vel, dt));
}

void pool_update(pool_t *p, float dt, Vector2 gravity, float drag) {
  for (int i = 0; i < PART_MAX; ++i)
    if (p->items[i].alive)
      step(&p->items[i], p, dt, gravity, drag);
}

void pool_draw(const pool_t *p) {
  for (int i = 0; i < PART_MAX; ++i)
    if (p->items[i].alive) {
      float a = p->items[i].life / p->items[i].max_life;
      DrawCircleV(p->items[i].pos, p->items[i].size,
                  Fade(p->items[i].color, a));
    }
}

int pool_live(const pool_t *p) { return p->live; }
