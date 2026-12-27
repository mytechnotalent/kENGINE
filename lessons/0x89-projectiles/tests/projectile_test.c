/**
 * @file projectile_test.c
 * @brief Tests for flying projectiles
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

#include "projectile.h"
#include <assert.h>
#include <math.h>
#include <stddef.h>

// Tolerance for float comparisons.
#define EPS 0.001f

// A world with no boxes and no pull.
static const proj_world_t EMPTY = {NULL, 0, {0, 0, 0}};
// A world with no boxes and a downward pull.
static const proj_world_t FALLING = {NULL, 0, {0, -10, 0}};
// A thin wall from x 5 to 5.1.
static const hs_box_t WALL[] = {{{5, -2, -2}, {5.1f, 2, 2}, 1}};
// The wall, still air.
static const proj_world_t WORLD = {WALL, 1, {0, 0, 0}};

/**
 * @brief Init starts the projectile at full life
 *
 * @param none
 * @return none
 */
static void test_init(void) {
  proj_t p;
  proj_init(&p, (Vector3){1, 2, 3}, (Vector3){4, 5, 6});
  assert(p.alive && p.life == PROJ_LIFE);
  assert(p.pos.x == 1 && p.vel.z == 6);
}

/**
 * @brief In empty space the projectile moves by velocity times time
 *
 * @param none
 * @return none
 */
static void test_free(void) {
  proj_t p;
  hs_hit_t h;
  proj_init(&p, (Vector3){0}, (Vector3){2, 0, 0});
  assert(!proj_update(&p, 0.5f, &EMPTY, &h));
  assert(!h.hit && p.alive && fabsf(p.pos.x - 1.0f) < EPS);
}

/**
 * @brief Gravity accelerates and curves the projectile
 *
 * @param none
 * @return none
 */
static void test_gravity(void) {
  proj_t p;
  hs_hit_t h;
  proj_init(&p, (Vector3){0}, (Vector3){0});
  proj_update(&p, 1.0f, &FALLING, &h);
  assert(fabsf(p.vel.y + 10.0f) < EPS && p.pos.y < 0.0f);
}

/**
 * @brief A hit stops on the wall and kills the projectile
 *
 * @param none
 * @return none
 */
static void test_hit(void) {
  proj_t p;
  hs_hit_t h;
  proj_init(&p, (Vector3){0}, (Vector3){10, 0, 0});
  assert(proj_update(&p, 1.0f, &WORLD, &h));
  assert(h.hit && h.id == 1 && !p.alive);
  assert(fabsf(p.pos.x - 5.0f) < EPS);
}

/**
 * @brief A fast projectile still stops at the thin wall
 *
 * @param none
 * @return none
 */
static void test_no_tunnel(void) {
  proj_t p;
  hs_hit_t h;
  proj_init(&p, (Vector3){0}, (Vector3){100, 0, 0});
  assert(proj_update(&p, 0.1f, &WORLD, &h));
  assert(h.hit && fabsf(p.pos.x - 5.0f) < EPS);
}

/**
 * @brief The projectile dies when its life runs out
 *
 * @param none
 * @return none
 */
static void test_expire(void) {
  proj_t p;
  hs_hit_t h;
  proj_init(&p, (Vector3){0}, (Vector3){0});
  for (int i = 0; i < 40; ++i)
    proj_update(&p, 0.1f, &EMPTY, &h);
  assert(!p.alive);
}

/**
 * @brief A zero frame changes nothing
 *
 * @param none
 * @return none
 */
static void test_zero_dt(void) {
  proj_t p;
  hs_hit_t h;
  proj_init(&p, (Vector3){3, 0, 0}, (Vector3){1, 0, 0});
  assert(!proj_update(&p, 0.0f, &EMPTY, &h));
  assert(p.pos.x == 3.0f);
}

/**
 * @brief A dead projectile does not move
 *
 * @param none
 * @return none
 */
static void test_dead(void) {
  proj_t p;
  hs_hit_t h;
  proj_init(&p, (Vector3){3, 0, 0}, (Vector3){1, 0, 0});
  p.alive = false;
  assert(!proj_update(&p, 1.0f, &EMPTY, &h));
  assert(p.pos.x == 3.0f);
}

int main(void) {
  test_init(), test_free(), test_gravity();
  test_hit(), test_no_tunnel();
  test_expire(), test_zero_dt(), test_dead();
  return 0;
}
