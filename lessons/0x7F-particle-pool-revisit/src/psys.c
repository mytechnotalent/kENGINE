/**
 * @file psys.c
 * @brief The particle system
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

#include "psys.h"
#include "raymath.h"

// Life given to each emitted particle in seconds.
#define PART_LIFE 1.5f

void psys_init(psys_t *p) {
  p->live = 0;
  p->pending = 0.0f;
}

/**
 * @brief Spawn one particle from the emitter
 *
 * @param p system
 * @param e emitter
 * @param r random generator
 * @return true when spawned
 */
static bool spawn(psys_t *p, const emitter_t *e, rng_t *r) {
  if (p->live >= PSYS_MAX)
    return false;
  spawned_t s = emit_one(e, r);
  psys_particle_t *q = &p->parts[p->live++];
  *q = (psys_particle_t){s.pos, s.vel, PART_LIFE, PART_LIFE};
  return true;
}

int psys_emit(psys_t *p, float rate, float dt, const emitter_t *e, rng_t *r) {
  p->pending += rate * dt;
  int n = 0;
  for (; p->pending >= 1.0f && spawn(p, e, r); ++n)
    p->pending -= 1.0f;
  return n;
}

/**
 * @brief One integration step of a particle
 *
 * @param q particle
 * @param dt seconds
 * @param g gravity
 * @param drag fraction lost per second
 * @return none
 */
static void step(psys_particle_t *q, float dt, Vector2 g, float drag) {
  q->vel =
      Vector2Add(Vector2Scale(q->vel, 1.0f - drag * dt), Vector2Scale(g, dt));
  q->pos = Vector2Add(q->pos, Vector2Scale(q->vel, dt));
  q->life -= dt;
}

/**
 * @brief Remove dead particles by swapping the last live one in
 *
 * @param p system
 * @return none
 */
static void cull(psys_t *p) {
  for (int i = p->live - 1; i >= 0; --i)
    if (p->parts[i].life <= 0.0f)
      p->parts[i] = p->parts[--p->live];
}

void psys_update(psys_t *p, float dt, Vector2 gravity, float drag) {
  for (int i = 0; i < p->live; ++i)
    step(&p->parts[i], dt, gravity, drag);
  cull(p);
}
