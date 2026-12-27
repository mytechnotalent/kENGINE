/**
 * @file projectile.c
 * @brief Flying projectiles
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

#include "projectile.h"
#include "raymath.h"
#include <math.h>

void proj_init(proj_t *p, Vector3 pos, Vector3 vel) {
  p->pos = pos;
  p->vel = vel;
  p->life = PROJ_LIFE;
  p->alive = true;
}

/**
 * @brief Apply gravity and age
 *
 * @param p projectile
 * @param dt seconds
 * @param gravity acceleration
 * @return none
 */
static void integrate(proj_t *p, float dt, Vector3 gravity) {
  p->vel = Vector3Add(p->vel, Vector3Scale(gravity, dt));
  p->life -= dt;
}

/**
 * @brief Number of substeps for a distance
 *
 * @param len distance
 * @return steps, at least one
 */
static int substeps(float len) {
  int n = (int)ceilf(len / PROJ_MAX_STEP);
  return n < 1 ? 1 : n;
}

/**
 * @brief One substep against the world
 *
 * @param p projectile
 * @param part substep movement
 * @param w world
 * @return the hit, hit.hit false when clear
 */
static hs_hit_t try_step(proj_t *p, Vector3 part, const proj_world_t *w) {
  hs_hit_t h = hs_cast(w->boxes, w->count, p->pos, part, 1.0f);
  p->pos = h.hit ? h.p : Vector3Add(p->pos, part);
  p->alive = p->alive && !h.hit;
  return h;
}

/**
 * @brief Move in substeps until a hit
 *
 * @param p projectile
 * @param move total movement
 * @param w world
 * @param out receives the hit
 * @return none
 */
static void advance(proj_t *p, Vector3 move, const proj_world_t *w,
                    hs_hit_t *out) {
  int steps = substeps(Vector3Length(move));
  Vector3 part = Vector3Scale(move, 1.0f / (float)steps);
  *out = (hs_hit_t){0};
  for (int i = 0; i < steps && !out->hit; ++i)
    *out = try_step(p, part, w);
}

bool proj_update(proj_t *p, float dt, const proj_world_t *w, hs_hit_t *out) {
  if (!p->alive || dt <= 0.0f)
    return false;
  integrate(p, dt, w->gravity);
  advance(p, Vector3Scale(p->vel, dt), w, out);
  p->alive = p->alive && p->life > 0.0f;
  return out->hit;
}
