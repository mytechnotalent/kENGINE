/**
 * @file sway_test.c
 * @brief Tests for the weapon sway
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

#include "panorama.h"
#include "sway.h"
#include "raymath.h"
#include <assert.h>
#include <math.h>

// Tolerance for float comparisons.
#define EPS 0.001f

/**
 * @brief Feed a constant look velocity for some frames
 *
 * @param s sway
 * @param vx horizontal velocity in radians per second
 * @param vy vertical velocity in radians per second
 * @param dt frame time
 * @param frames number of frames
 * @return none
 */
static void spin(sway_t *s, float vx, float vy, float dt, int frames) {
  for (int i = 0; i < frames; ++i)
    sway_update(s, (Vector2){vx * dt, vy * dt}, dt);
}

/**
 * @brief A new sway is centered
 *
 * @param none
 * @return none
 */
static void test_init(void) {
  sway_t s;
  sway_init(&s);
  assert(s.offset.x == 0.0f && s.offset.y == 0.0f);
}

/**
 * @brief The gun lags opposite to the look on each axis
 *
 * @param none
 * @return none
 */
static void test_opposite(void) {
  sway_t s;
  sway_init(&s);
  sway_update(&s, (Vector2){0.1f, 0.0f}, 0.1f);
  assert(s.offset.x < 0.0f);
  sway_update(&s, (Vector2){0.0f, 0.1f}, 0.1f);
  assert(s.offset.y < 0.0f);
}

/**
 * @brief One varied turn and its bound check
 *
 * @param s sway
 * @param i frame index
 * @return none
 */
static void turn(sway_t *s, int i) {
  float vx = sinf(i * 0.3f) * 6.0f, vy = cosf(i * 0.2f) * 6.0f;
  sway_update(s, (Vector2){vx * 0.016f, vy * 0.016f}, 0.016f);
  assert(Vector2Length(s->offset) <= SWAY_MAX + EPS);
}

/**
 * @brief The lag never exceeds its maximum length
 *
 * @param none
 * @return none
 */
static void test_bounds(void) {
  sway_t s;
  sway_init(&s);
  for (int i = 0; i < 500; ++i)
    turn(&s, i);
}

/**
 * @brief The same turn speed converges to the same lag at any frame rate
 *
 * @param none
 * @return none
 */
static void test_steady_state(void) {
  sway_t a, b;
  sway_init(&a), sway_init(&b);
  spin(&a, 1.0f, 0.0f, 1.0f / 60.0f, 500);
  spin(&b, 1.0f, 0.0f, 1.0f / 120.0f, 500);
  assert(fabsf(a.offset.x - b.offset.x) < 0.01f);
  assert(fabsf(a.offset.x + SWAY_GAIN) < 0.01f);
}

/**
 * @brief Stopping the look eases the gun back to center
 *
 * @param none
 * @return none
 */
static void test_settle(void) {
  sway_t s;
  sway_init(&s);
  spin(&s, 5.0f, 3.0f, 1.0f / 60.0f, 30);
  assert(Vector2Length(s.offset) > 1.0f);
  spin(&s, 0.0f, 0.0f, 1.0f / 60.0f, 240);
  assert(Vector2Length(s.offset) < 0.01f);
}

/**
 * @brief A zero frame does nothing
 *
 * @param none
 * @return none
 */
static void test_zero_dt(void) {
  sway_t s;
  sway_init(&s);
  sway_update(&s, (Vector2){1, 1}, 0.0f);
  assert(s.offset.x == 0.0f && s.offset.y == 0.0f);
}

/**
 * @brief A fast turn settles at the cap
 *
 * @param none
 * @return none
 */
static void test_cap(void) {
  sway_t s;
  sway_init(&s);
  spin(&s, 5.0f, 0.0f, 1.0f / 60.0f, 500);
  assert(fabsf(s.offset.x + SWAY_MAX) < 0.01f);
}

/**
 * @brief Posts cover the whole width at every heading
 *
 * @param none
 * @return none
 */
static void test_panorama(void) {
  for (float yaw = -10.0f; yaw < 10.0f; yaw += 0.05f) {
    float x = pano_x(0, yaw);
    assert(x >= 0.0f && x < (float)PANO_POST);
    assert(pano_x(9, yaw) >= 800.0f - (float)PANO_POST);
  }
}

int main(void) {
  test_init(), test_opposite();
  test_bounds(), test_steady_state();
  test_settle(), test_zero_dt();
  test_cap();
  test_panorama();
  return 0;
}
