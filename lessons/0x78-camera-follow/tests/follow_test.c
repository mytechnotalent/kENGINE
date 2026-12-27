/**
 * @file follow_test.c
 * @brief Tests for the follow camera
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

#include "follow.h"
#include "raymath.h"
#include <assert.h>
#include <math.h>

// Tolerance for float comparisons.
#define EPS 0.001f
// Dead zone used by every case.
static const Vector2 DEAD = {100, 100};

/**
 * @brief Init stores its fields
 *
 * @param none
 * @return none
 */
static void test_init(void) {
  follow_t c;
  follow_init(&c, (Vector2){10, 20}, DEAD, 30, 5);
  assert(c.pos.x == 10 && c.ahead == 30 && c.smooth == 5);
}

/**
 * @brief A target inside the dead zone does not move the camera
 *
 * @param none
 * @return none
 */
static void test_inside(void) {
  follow_t c;
  follow_init(&c, (Vector2){0, 0}, DEAD, 0, 5);
  Vector2 g = follow_goal(&c, (Vector2){30, -30}, (Vector2){0});
  assert(Vector2Length(g) < EPS);
}

/**
 * @brief A target outside moves the camera by the excess only
 *
 * @param none
 * @return none
 */
static void test_outside(void) {
  follow_t c;
  follow_init(&c, (Vector2){0, 0}, DEAD, 0, 5);
  Vector2 g = follow_goal(&c, (Vector2){80, 0}, (Vector2){0});
  assert(fabsf(g.x - 30) < EPS && fabsf(g.y) < EPS);
}

/**
 * @brief Look-ahead offsets toward the velocity
 *
 * @param none
 * @return none
 */
static void test_ahead(void) {
  follow_t c;
  follow_init(&c, (Vector2){0, 0}, (Vector2){0, 0}, 50, 5);
  Vector2 g = follow_goal(&c, (Vector2){0, -1}, (Vector2){0, -10});
  assert(fabsf(g.y + 51) < EPS && fabsf(g.x) < EPS);
}

/**
 * @brief Updating approaches but does not jump, and dt 0 does nothing
 *
 * @param none
 * @return none
 */
static void test_update(void) {
  follow_t c;
  follow_init(&c, (Vector2){0, 0}, (Vector2){1, 1}, 0, 5);
  follow_update(&c, (Vector2){200, 0}, (Vector2){0}, 0.0f);
  assert(c.pos.x == 0);
  follow_update(&c, (Vector2){200, 0}, (Vector2){0}, 0.1f);
  assert(c.pos.x > 0 && c.pos.x < 200);
}

/**
 * @brief Clamping keeps the view inside, and centers a small world
 *
 * @param none
 * @return none
 */
static void test_clamp(void) {
  Rectangle world = {0, 0, 1000, 500};
  Vector2 p = follow_clamp((Vector2){-50, 900}, (Vector2){400, 225}, world);
  assert(p.x == 400 && p.y == 275);
  Vector2 q = follow_clamp((Vector2){0, 0}, (Vector2){400, 300}, world);
  assert(fabsf(q.x - 400) < EPS && fabsf(q.y - 250) < EPS);
}

/**
 * @brief Start a camera and run a target to the right at 400 units per second
 *
 * @param c camera
 * @param frames frames at 60 per second
 * @return target x at the end
 */
static float run_right(follow_t *c, int frames) {
  float x = 0.0f;
  follow_init(c, (Vector2){0, 0}, DEAD, 180, 4);
  for (int i = 0; i < frames; ++i)
    x += 400.0f / 60.0f,
        follow_update(c, (Vector2){x, 0}, (Vector2){400, 0}, 1.0f / 60.0f);
  return x;
}

/**
 * @brief Inside the box nothing scrolls, after it the camera leads the target
 *
 * @param none
 * @return none
 */
static void test_leads(void) {
  follow_t c;
  assert(run_right(&c, 7) < 50 && c.pos.x == 0);
  float x = run_right(&c, 120);
  assert(c.pos.x > x + 50);
}

/**
 * @brief When the target stops the camera rests with the target in the box
 *
 * @param none
 * @return none
 */
static void test_stops(void) {
  follow_t c;
  float x = run_right(&c, 120);
  for (int i = 0; i < 300; ++i)
    follow_update(&c, (Vector2){x, 0}, (Vector2){0}, 1.0f / 60.0f);
  assert(!c.leading && fabsf(c.pos.x - x) < 50.1f);
}

int main(void) {
  test_init(), test_inside();
  test_outside(), test_ahead();
  test_update(), test_clamp();
  test_leads(), test_stops();
  return 0;
}
