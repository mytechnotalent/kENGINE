/**
 * @file psys.h
 * @brief Header for the particle system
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

#ifndef PSYS_H
#define PSYS_H

#include "emitter.h"
#include "raylib.h"
#include "rng.h"

// Maximum particles.
#define PSYS_MAX 256

/**
 * @brief One simulated particle
 */
typedef struct {
  Vector2 pos; // Center.
  Vector2 vel; // Velocity.
  float life;  // Seconds left.
  float max;   // Starting life.
} psys_particle_t;

/**
 * @brief A pool plus an emission debt
 */
typedef struct {
  psys_particle_t parts[PSYS_MAX]; // Slots.
  int live;                        // Alive.
  float pending;                   // Fractional emission debt.
} psys_t;

/**
 * @brief Empty the pool
 *
 * @param p system
 * @return none
 */
void psys_init(psys_t *p);

/**
 * @brief Emit particles at a rate
 *
 * The fractional remainder carries to the next call, so the count depends on
 * elapsed time, not frame rate.
 *
 * @param p system
 * @param rate particles per second
 * @param dt seconds since the last call
 * @param e emitter
 * @param r random generator
 * @return number spawned
 */
int psys_emit(psys_t *p, float rate, float dt, const emitter_t *e, rng_t *r);

/**
 * @brief Move, age and cull the particles
 *
 * @param p system
 * @param dt seconds since the last frame
 * @param gravity acceleration
 * @param drag fraction of velocity lost per second
 * @return none
 */
void psys_update(psys_t *p, float dt, Vector2 gravity, float drag);

#endif // PSYS_H
