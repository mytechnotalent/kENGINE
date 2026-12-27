/**
 * @file psys_test.c
 * @brief Tests for the particle system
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
#include <assert.h>
#include <math.h>

// Tolerance for float comparisons.
#define EPS 0.001f
// An emitter at (10, 20) pointing right at speed 5.
static const emitter_t EM = {{10, 20}, SHAPE_POINT, {1, 1}, 5.0f, 0.0f, {1, 0}};

/**
 * @brief A new pool is empty
 *
 * @param none
 * @return none
 */
static void test_init(void) {
  psys_t p;
  psys_init(&p);
  assert(p.live == 0 && p.pending == 0.0f);
}

/**
 * @brief Emit ten times at 10 per second for a tenth of a second
 *
 * @param p system
 * @param r rng
 * @return total spawned
 */
static int ten_calls(psys_t *p, rng_t *r) {
  int total = 0;
  for (int i = 0; i < 10; ++i)
    total += psys_emit(p, 10.0f, 0.1f, &EM, r);
  return total;
}

/**
 * @brief Emission accumulates the fraction across calls
 *
 * @param none
 * @return none
 */
static void test_rate(void) {
  psys_t p;
  rng_t r;
  psys_init(&p);
  rng_seed(&r, 1);
  assert(ten_calls(&p, &r) == 10 && p.live == 10);
}

/**
 * @brief Spawn half a second of emission at 5 per second
 *
 * @param n calls
 * @param p system
 * @param r rng
 * @return spawned
 */
static int half(int n, psys_t *p, rng_t *r) {
  int total = 0;
  for (int i = 0; i < n; ++i)
    total += psys_emit(p, 5.0f, 0.5f, &EM, r);
  return total;
}

/**
 * @brief The same elapsed time gives the same count at any frame rate
 *
 * @param none
 * @return none
 */
static void test_fps_independent(void) {
  psys_t a, b;
  rng_t ra, rb;
  psys_init(&a), psys_init(&b);
  rng_seed(&ra, 2), rng_seed(&rb, 2);
  assert(half(2, &a, &ra) == 5);
  assert(psys_emit(&b, 5.0f, 1.0f, &EM, &rb) == 5);
}

/**
 * @brief A pool filled to capacity
 *
 * @param p system
 * @param r rng
 * @return none
 */
static void full(psys_t *p, rng_t *r) {
  psys_init(p);
  rng_seed(r, 3);
  psys_emit(p, 10000.0f, 1.0f, &EM, r);
}

/**
 * @brief The pool stops at capacity
 *
 * @param none
 * @return none
 */
static void test_capacity(void) {
  psys_t p;
  rng_t r;
  full(&p, &r);
  assert(p.live == PSYS_MAX);
  assert(psys_emit(&p, 100.0f, 1.0f, &EM, &r) == 0);
}

/**
 * @brief Seed the generator and spawn one particle
 *
 * @param p system
 * @param r rng
 * @return none
 */
static void spawn_one(psys_t *p, rng_t *r) {
  psys_init(p);
  rng_seed(r, 4);
  psys_emit(p, 1.0f, 1.0f, &EM, r);
}

/**
 * @brief Spawned particles take the emitter's state
 *
 * @param none
 * @return none
 */
static void test_spawn_data(void) {
  psys_t p;
  rng_t r;
  spawn_one(&p, &r);
  assert(Vector2Equals(p.parts[0].pos, (Vector2){10, 20}));
  assert(fabsf(Vector2Length(p.parts[0].vel) - 5.0f) < EPS);
}

/**
 * @brief Updating moves and ages the particle
 *
 * @param none
 * @return none
 */
static void test_update(void) {
  psys_t p;
  rng_t r;
  spawn_one(&p, &r);
  psys_update(&p, 0.5f, (Vector2){0, 10}, 0.0f);
  assert(p.parts[0].pos.x > 10.0f && p.parts[0].life < 1.5f);
}

/**
 * @brief Run the pool for two seconds of small steps
 *
 * @param p system
 * @return none
 */
static void run_2s(psys_t *p) {
  for (int i = 0; i < 40; ++i)
    psys_update(p, 0.05f, (Vector2){0, 10}, 0.0f);
}

/**
 * @brief Every particle eventually dies
 *
 * @param none
 * @return none
 */
static void test_update_kills(void) {
  psys_t p;
  rng_t r;
  spawn_one(&p, &r);
  run_2s(&p);
  assert(p.live == 0);
}

int main(void) {
  test_init(), test_rate();
  test_fps_independent(), test_capacity();
  test_spawn_data(), test_update(), test_update_kills();
  return 0;
}
