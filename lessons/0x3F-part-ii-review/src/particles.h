/**
 * @file particles.h
 * @brief Header for the particle pool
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

#ifndef PARTICLES_H
#define PARTICLES_H

#include "raylib.h"
#include <stdbool.h>

// Maximum particles in one pool.
#define PART_MAX 512

/**
 * @brief One particle
 */
typedef struct {
  Vector2 pos;    // Center in screen pixels.
  Vector2 vel;    // Velocity in pixels per second.
  float life;     // Seconds left.
  float max_life; // Starting life.
  float size;     // Radius in pixels.
  Color color;    // Fill color.
  bool alive;     // Slot in use.
} particle_t;

/**
 * @brief A fixed pool of particles
 */
typedef struct {
  particle_t items[PART_MAX]; // Slots.
  int live;                   // Alive particles.
  int cursor;                 // Round-robin search start.
} pool_t;

/**
 * @brief Empty the pool
 *
 * @param p pool
 * @return none
 */
void pool_init(pool_t *p);

/**
 * @brief Put one particle in a free slot
 *
 * @param p pool
 * @param proto particle to copy, its alive flag is overwritten
 * @return false when the pool is full
 */
bool pool_spawn(pool_t *p, particle_t proto);

/**
 * @brief Age and move every live particle
 *
 * @param p pool
 * @param dt seconds since the last frame
 * @param gravity acceleration in pixels per second squared
 * @param drag slowing rate per second, 0 for none
 * @return none
 */
void pool_update(pool_t *p, float dt, Vector2 gravity, float drag);

/**
 * @brief Draw every live particle, faded by its remaining life
 *
 * @param p pool
 * @return none
 */
void pool_draw(const pool_t *p);

/**
 * @brief Number of live particles
 *
 * @param p pool
 * @return count
 */
int pool_live(const pool_t *p);

#endif // PARTICLES_H
