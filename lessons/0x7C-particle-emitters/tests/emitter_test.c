/**
 * @file emitter_test.c
 * @brief Tests for particle emitters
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
 * FROM, OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS
 * IN THE SOFTWARE.
 */

#include "emitter.h"
#include "raymath.h"
#include <assert.h>
#include <math.h>

// Tolerance for float comparisons.
#define EPS 0.001f

/**
 * @brief A basic emitter at (100, 50), pointing up, speed 10
 *
 * @param shape spawn volume
 * @return emitter
 */
static emitter_t base(shape_t shape) {
  return (emitter_t){{100, 50}, shape, {30, 20}, 10.0f, 0.5f, {0, -1}};
}

/**
 * @brief Emit and check a position
 *
 * @param e emitter
 * @param r rng
 * @param n repeats
 * @return none
 */
static void check_exact(emitter_t *e, rng_t *r, int n) {
  for (int i = 0; i < n; ++i) {
    spawned_t s = emit_one(e, r);
    assert(fabsf(s.pos.x - 100.0f) < EPS && fabsf(s.pos.y - 50.0f) < EPS);
  }
}

/**
 * @brief The point shape spawns exactly at the source
 *
 * @param none
 * @return none
 */
static void test_point(void) {
  emitter_t e = base(SHAPE_POINT);
  rng_t r;
  rng_seed(&r, 1);
  check_exact(&e, &r, 20);
}

/**
 * @brief Emit inside a radius and check
 *
 * @param e emitter
 * @param r rng
 * @param n repeats
 * @return none
 */
static void check_radius(emitter_t *e, rng_t *r, int n) {
  for (int i = 0; i < n; ++i) {
    spawned_t s = emit_one(e, r);
    assert(Vector2Distance(s.pos, e->pos) <= e->size.x + EPS);
  }
}

/**
 * @brief The circle shape stays inside its radius
 *
 * @param none
 * @return none
 */
static void test_circle(void) {
  emitter_t e = base(SHAPE_CIRCLE);
  rng_t r;
  rng_seed(&r, 2);
  check_radius(&e, &r, 50);
}

/**
 * @brief Emit and check the box extents
 *
 * @param e emitter
 * @param r rng
 * @param n repeats
 * @return none
 */
static void check_box(emitter_t *e, rng_t *r, int n) {
  for (int i = 0; i < n; ++i) {
    spawned_t s = emit_one(e, r);
    assert(fabsf(s.pos.x - e->pos.x) <= e->size.x + EPS);
    assert(fabsf(s.pos.y - e->pos.y) <= e->size.y + EPS);
  }
}

/**
 * @brief The box shape stays inside its extents
 *
 * @param none
 * @return none
 */
static void test_box(void) {
  emitter_t e = base(SHAPE_BOX);
  rng_t r;
  rng_seed(&r, 3);
  check_box(&e, &r, 50);
}

/**
 * @brief Angle between a velocity and the emitter's direction
 *
 * @param e emitter
 * @param vel velocity
 * @return angle in radians
 */
static float vel_angle(const emitter_t *e, Vector2 vel) {
  Vector2 d = Vector2Normalize(vel);
  float dot = Vector2DotProduct(d, e->dir);
  return acosf(fmaxf(-1.0f, fminf(1.0f, dot)));
}

/**
 * @brief Emit and check speed and spread
 *
 * @param e emitter
 * @param r rng
 * @param n repeats
 * @return none
 */
static void check_vel(emitter_t *e, rng_t *r, int n) {
  for (int i = 0; i < n; ++i) {
    spawned_t s = emit_one(e, r);
    assert(fabsf(Vector2Length(s.vel) - e->speed) < EPS);
    assert(vel_angle(e, s.vel) <= e->spread + EPS);
  }
}

/**
 * @brief Velocity keeps its speed and stays within the spread
 *
 * @param none
 * @return none
 */
static void test_velocity(void) {
  emitter_t e = base(SHAPE_POINT);
  rng_t r;
  rng_seed(&r, 4);
  check_vel(&e, &r, 50);
}

/**
 * @brief Zero spread is exactly the base direction
 *
 * @param none
 * @return none
 */
static void test_no_spread(void) {
  emitter_t e = base(SHAPE_POINT);
  rng_t r;
  rng_seed(&r, 5);
  e.spread = 0.0f;
  spawned_t s = emit_one(&e, &r);
  assert(fabsf(s.vel.x) < EPS && fabsf(s.vel.y + e.speed) < EPS);
}

/**
 * @brief The same seed repeats and another seed differs
 *
 * @param none
 * @return none
 */
static void test_determinism(void) {
  emitter_t e = base(SHAPE_CIRCLE);
  rng_t a, b, c;
  rng_seed(&a, 9), rng_seed(&b, 9), rng_seed(&c, 10);
  spawned_t sa = emit_one(&e, &a), sb = emit_one(&e, &b), sc = emit_one(&e, &c);
  assert(Vector2Equals(sa.pos, sb.pos));
  assert(!Vector2Equals(sa.pos, sc.pos));
}

/**
 * @brief Count spawns within half the radius, a quarter of the area
 *
 * @param e emitter
 * @param r generator
 * @param n spawns
 * @return count
 */
static int count_inner(const emitter_t *e, rng_t *r, int n) {
  int inner = 0;
  for (int i = 0; i < n; ++i)
    inner += Vector2Distance(emit_one(e, r).pos, e->pos) < e->size.x * 0.5f;
  return inner;
}

/**
 * @brief The disc is filled evenly, so a quarter lands in the inner quarter
 *
 * @param none
 * @return none
 */
static void test_disc_density(void) {
  emitter_t e = base(SHAPE_CIRCLE);
  rng_t r;
  rng_seed(&r, 6);
  int inner = count_inner(&e, &r, 10000);
  assert(inner > 2300 && inner < 2700);
}

int main(void) {
  test_point(), test_circle();
  test_box(), test_velocity();
  test_no_spread(), test_determinism(), test_disc_density();
  return 0;
}
