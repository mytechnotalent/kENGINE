/**
 * @file hitscan_test.c
 * @brief Tests for hitscan rays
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

#include "hitscan.h"
#include <assert.h>
#include <math.h>

// Tolerance for float comparisons.
#define EPS 0.001f

/**
 * @brief A box from x0 to x1, y 0..2, z -1..1
 *
 * @param x0 low x
 * @param x1 high x
 * @param id identity
 * @return box
 */
static hs_box_t box(float x0, float x1, int id) {
  return (hs_box_t){{x0, 0, -1}, {x1, 2, 1}, id};
}

/**
 * @brief A ray straight ahead hits the near face
 *
 * @param none
 * @return none
 */
static void test_hit(void) {
  hs_box_t b = box(2, 4, 7);
  hs_hit_t h = hs_cast(&b, 1, (Vector3){0, 1, 0}, (Vector3){1, 0, 0}, 10);
  assert(h.hit && h.id == 7 && fabsf(h.t - 2.0f) < EPS);
  assert(fabsf(h.p.x - 2.0f) < EPS && fabsf(h.p.y - 1.0f) < EPS);
}

/**
 * @brief A ray beside the box misses
 *
 * @param none
 * @return none
 */
static void test_miss(void) {
  hs_box_t b = box(2, 4, 7);
  assert(!hs_cast(&b, 1, (Vector3){0, 5, 0}, (Vector3){1, 0, 0}, 10).hit);
}

/**
 * @brief The nearest box wins whatever the array order
 *
 * @param none
 * @return none
 */
static void test_nearest(void) {
  hs_box_t bs[2] = {box(6, 8, 1), box(2, 4, 2)};
  hs_hit_t h = hs_cast(bs, 2, (Vector3){0, 1, 0}, (Vector3){1, 0, 0}, 10);
  assert(h.hit && h.id == 2 && fabsf(h.t - 2.0f) < EPS);
}

/**
 * @brief A ray starting inside hits at zero
 *
 * @param none
 * @return none
 */
static void test_inside(void) {
  hs_box_t b = box(2, 4, 7);
  hs_hit_t h = hs_cast(&b, 1, (Vector3){3, 1, 0}, (Vector3){1, 0, 0}, 10);
  assert(h.hit && h.t == 0.0f);
}

/**
 * @brief A parallel ray outside its slab misses
 *
 * @param none
 * @return none
 */
static void test_parallel(void) {
  hs_box_t b = box(2, 4, 7);
  assert(!hs_cast(&b, 1, (Vector3){3, 5, 0}, (Vector3){0, 0, 1}, 10).hit);
}

/**
 * @brief A zero direction hits only from inside
 *
 * @param none
 * @return none
 */
static void test_zero_dir(void) {
  hs_box_t b = box(2, 4, 7);
  hs_hit_t h = hs_cast(&b, 1, (Vector3){3, 1, 0}, (Vector3){0, 0, 0}, 10);
  assert(h.hit && h.t == 0.0f);
  assert(!hs_cast(&b, 1, (Vector3){3, 1, 5}, (Vector3){0, 0, 0}, 10).hit);
}

/**
 * @brief A box behind the origin is not hit
 *
 * @param none
 * @return none
 */
static void test_behind(void) {
  hs_box_t b = box(-4, -2, 7);
  assert(!hs_cast(&b, 1, (Vector3){0, 1, 0}, (Vector3){1, 0, 0}, 10).hit);
}

/**
 * @brief The maximum distance cuts off far boxes
 *
 * @param none
 * @return none
 */
static void test_max(void) {
  hs_box_t b = box(5, 6, 7);
  assert(!hs_cast(&b, 1, (Vector3){0, 1, 0}, (Vector3){1, 0, 0}, 4).hit);
  hs_hit_t h = hs_cast(&b, 1, (Vector3){0, 1, 0}, (Vector3){1, 0, 0}, 6);
  assert(h.hit && fabsf(h.t - 5.0f) < EPS);
}

/**
 * @brief Distances are in direction units
 *
 * @param none
 * @return none
 */
static void test_units(void) {
  hs_box_t b = box(2, 4, 7);
  hs_hit_t h = hs_cast(&b, 1, (Vector3){0, 1, 0}, (Vector3){2, 0, 0}, 10);
  assert(h.hit && fabsf(h.t - 1.0f) < EPS);
}

/**
 * @brief An empty world hits nothing
 *
 * @param none
 * @return none
 */
static void test_empty(void) {
  hs_box_t b = box(2, 4, 7);
  hs_hit_t h = hs_cast(&b, 0, (Vector3){0, 1, 0}, (Vector3){1, 0, 0}, 10);
  assert(!h.hit && h.id == -1);
}

/**
 * @brief Two boxes at the same distance keep the first one
 *
 * @param none
 * @return none
 */
static void test_tie(void) {
  hs_box_t bs[2] = {box(2, 4, 1), box(2, 6, 2)};
  hs_hit_t h = hs_cast(bs, 2, (Vector3){0, 1, 0}, (Vector3){1, 0, 0}, 10);
  assert(h.hit && h.id == 1);
}

int main(void) {
  test_hit(), test_miss(), test_nearest();
  test_inside(), test_parallel(), test_zero_dir();
  test_behind(), test_max(), test_units(), test_empty();
  test_tie();
  return 0;
}
