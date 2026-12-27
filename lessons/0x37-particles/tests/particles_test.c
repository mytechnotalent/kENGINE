/**
 * @file particles_test.c
 * @brief Tests for the particle pool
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
#include <assert.h>
#include <math.h>

// Tolerance for float comparisons.
#define EPS 0.001f

/**
 * @brief A prototype at the origin with a given life
 *
 * @param life seconds
 * @return particle
 */
static particle_t proto(float life) {
  return (particle_t){{0, 0}, {10, 0}, life, life, 3.0f, WHITE, false};
}

/**
 * @brief A new pool is empty
 *
 * @param none
 * @return none
 */
static void test_init(void) {
  pool_t p;
  pool_init(&p);
  assert(pool_live(&p) == 0);
}

/**
 * @brief Spawning stores the particle and counts it
 *
 * @param none
 * @return none
 */
static void test_spawn(void) {
  pool_t p;
  pool_init(&p);
  assert(pool_spawn(&p, proto(1.0f)));
  assert(pool_live(&p) == 1 && p.items[0].alive);
}

/**
 * @brief The pool stops at PART_MAX
 *
 * @param none
 * @return none
 */
static void test_full(void) {
  pool_t p;
  pool_init(&p);
  for (int i = 0; i < PART_MAX; ++i)
    assert(pool_spawn(&p, proto(1.0f)));
  assert(!pool_spawn(&p, proto(1.0f)));
}

/**
 * @brief A spawned particle after half a second
 *
 * @param p pool
 * @return none
 */
static void run_half(pool_t *p) {
  pool_init(p);
  pool_spawn(p, proto(1.0f));
  pool_update(p, 0.5f, (Vector2){0, 100}, 0.0f);
}

/**
 * @brief Updating ages and accelerates a particle
 *
 * @param none
 * @return none
 */
static void test_update(void) {
  pool_t p;
  run_half(&p);
  assert(p.items[0].life < 0.51f);
  assert(p.items[0].vel.y > 0.0f);
}

/**
 * @brief The accelerated particle moves
 *
 * @param none
 * @return none
 */
static void test_update_moves(void) {
  pool_t p;
  run_half(&p);
  assert(p.items[0].pos.x > 0.0f);
}

/**
 * @brief Drag shrinks the velocity
 *
 * @param none
 * @return none
 */
static void test_drag(void) {
  pool_t p;
  pool_init(&p);
  pool_spawn(&p, proto(1.0f));
  pool_update(&p, 0.5f, (Vector2){0, 0}, 1.0f);
  assert(fabsf(p.items[0].vel.x - 10.0f * expf(-0.5f)) < EPS);
}

/**
 * @brief An expired particle frees its slot
 *
 * @param none
 * @return none
 */
static void test_expire(void) {
  pool_t p;
  pool_init(&p);
  pool_spawn(&p, proto(0.1f));
  pool_update(&p, 0.2f, (Vector2){0, 0}, 0.0f);
  assert(pool_live(&p) == 0 && !p.items[0].alive);
}

/**
 * @brief A freed slot is reused
 *
 * @param none
 * @return none
 */
static void test_reuse(void) {
  pool_t p;
  pool_init(&p);
  pool_spawn(&p, proto(0.1f));
  pool_update(&p, 0.2f, (Vector2){0, 0}, 0.0f);
  assert(pool_spawn(&p, proto(1.0f)));
  assert(pool_live(&p) == 1);
}

int main(void) {
  test_init(), test_spawn(), test_full();
  test_update(), test_update_moves(), test_drag();
  test_expire(), test_reuse();
  return 0;
}
