/**
 * @file emitter.h
 * @brief Header for particle emitters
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

#ifndef EMITTER_H
#define EMITTER_H

#include "raylib.h"
#include "rng.h"

/**
 * @brief Spawn volume shapes
 */
typedef enum {
  SHAPE_POINT,  // All at the source.
  SHAPE_CIRCLE, // Uniform disc.
  SHAPE_BOX,    // Uniform rectangle.
  SHAPE_KINDS,  // Number of shapes.
} shape_t;

/**
 * @brief Particle emission parameters
 */
typedef struct {
  Vector2 pos;   // Source position.
  shape_t shape; // Spawn volume.
  Vector2 size;  // Radius or half extents.
  float speed;   // Initial speed.
  float spread;  // Direction spread in radians.
  Vector2 dir;   // Base direction, unit length.
} emitter_t;

/**
 * @brief One spawned particle
 */
typedef struct {
  Vector2 pos; // Spawn position.
  Vector2 vel; // Initial velocity.
} spawned_t;

/**
 * @brief Emit one particle
 *
 * @param e emitter
 * @param r random generator
 * @return spawn position and velocity
 */
spawned_t emit_one(const emitter_t *e, rng_t *r);

#endif // EMITTER_H
