/**
 * @file projectile.h
 * @brief Header for flying projectiles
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

#ifndef PROJECTILE_H
#define PROJECTILE_H

#include "hitscan.h"
#include "raylib.h"
#include <stdbool.h>

// Lifetime in seconds.
#define PROJ_LIFE 3.0f
// Longest substep in world units.
#define PROJ_MAX_STEP 0.25f

/**
 * @brief A flying projectile
 */
typedef struct {
  Vector3 pos; // Position.
  Vector3 vel; // Velocity.
  float life;  // Seconds left.
  bool alive;  // Still flying.
} proj_t;

/**
 * @brief The boxes and pull a projectile flies through
 */
typedef struct {
  const hs_box_t *boxes; // Boxes.
  int count;             // Box count.
  Vector3 gravity;       // Downward pull.
} proj_world_t;

/**
 * @brief Start a projectile at full life
 *
 * @param p projectile
 * @param pos position
 * @param vel velocity
 * @return none
 */
void proj_init(proj_t *p, Vector3 pos, Vector3 vel);

/**
 * @brief Apply gravity, age and sweep the frame's path
 *
 * The path is split into short substeps, each cast against the boxes, so
 * a fast projectile stops at the first surface it crosses instead of
 * jumping past it.
 *
 * @param p projectile
 * @param dt seconds since the last frame
 * @param w world
 * @param out receives the hit, out->hit false when clear
 * @return true when this frame hit something
 */
bool proj_update(proj_t *p, float dt, const proj_world_t *w, hs_hit_t *out);

#endif // PROJECTILE_H
