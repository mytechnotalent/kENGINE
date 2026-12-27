/**
 * @file emitter.c
 * @brief Particle emitters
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

#include "emitter.h"
#include "raymath.h"
#include <math.h>

/**
 * @brief Uniform point in a disc
 *
 * @param e emitter
 * @param r random generator
 * @return offset
 */
static Vector2 disc_offset(const emitter_t *e, rng_t *r) {
  float a = rng_float(r) * 2.0f * PI;
  float d = sqrtf(rng_float(r)) * e->size.x;
  return (Vector2){cosf(a) * d, sinf(a) * d};
}

/**
 * @brief Uniform point in a rectangle
 *
 * @param e emitter
 * @param r random generator
 * @return offset
 */
static Vector2 box_offset(const emitter_t *e, rng_t *r) {
  return (Vector2){(rng_float(r) * 2.0f - 1.0f) * e->size.x,
                   (rng_float(r) * 2.0f - 1.0f) * e->size.y};
}

/**
 * @brief Spawn offset for a shape
 *
 * @param e emitter
 * @param r random generator
 * @return offset from the source
 */
static Vector2 spawn_offset(const emitter_t *e, rng_t *r) {
  if (e->shape == SHAPE_CIRCLE)
    return disc_offset(e, r);
  if (e->shape == SHAPE_BOX)
    return box_offset(e, r);
  return (Vector2){0};
}

/**
 * @brief Initial velocity with spread around the base direction
 *
 * @param e emitter
 * @param r random generator
 * @return velocity
 */
static Vector2 spawn_velocity(const emitter_t *e, rng_t *r) {
  float a = (rng_float(r) * 2.0f - 1.0f) * e->spread;
  return Vector2Scale(Vector2Rotate(e->dir, a), e->speed);
}

spawned_t emit_one(const emitter_t *e, rng_t *r) {
  Vector2 off = spawn_offset(e, r);
  return (spawned_t){Vector2Add(e->pos, off), spawn_velocity(e, r)};
}
