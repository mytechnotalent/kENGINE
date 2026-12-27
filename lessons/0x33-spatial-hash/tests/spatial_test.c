/**
 * @file spatial_test.c
 * @brief Tests for the spatial hash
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

#include "spatial.h"
#include <assert.h>

// Result buffer for the queries.
static int out[16];
// Points in the random cloud.
#define CLOUD 500
// The cloud, and a result buffer large enough for all of it.
static Vector2 cloud[CLOUD];
static int many[SPATIAL_MAX];

/**
 * @brief An empty hash finds nothing
 *
 * @param none
 * @return none
 */
static void test_empty(void) {
  spatial_t s;
  spatial_init(&s);
  assert(spatial_query(&s, (Vector2){0, 0}, 10.0f, out, 16) == 0);
}

/**
 * @brief An inserted item is found at its position
 *
 * @param none
 * @return none
 */
static void test_one(void) {
  spatial_t s;
  spatial_init(&s);
  spatial_insert(&s, 7, (Vector2){10, 10});
  assert(spatial_query(&s, (Vector2){10, 10}, 5.0f, out, 16) == 1);
  assert(out[0] == 7);
}

/**
 * @brief Distant items are not returned
 *
 * @param none
 * @return none
 */
static void test_far(void) {
  spatial_t s;
  spatial_init(&s);
  spatial_insert(&s, 1, (Vector2){500, 500});
  assert(spatial_query(&s, (Vector2){0, 0}, 20.0f, out, 16) == 0);
}

/**
 * @brief Negative coordinates hash like any other
 *
 * @param none
 * @return none
 */
static void test_negative(void) {
  spatial_t s;
  spatial_init(&s);
  spatial_insert(&s, 3, (Vector2){-40, -70});
  assert(spatial_query(&s, (Vector2){-40, -70}, 5.0f, out, 16) == 1);
}

/**
 * @brief Whether the results are exactly two ids in any order
 *
 * @param n result count
 * @param a first id
 * @param b second id
 * @return true when both are present
 */
static bool has2(int n, int a, int b) {
  return n == 2 &&
         ((out[0] == a && out[1] == b) || (out[0] == b && out[1] == a));
}

/**
 * @brief The radius is exact, not the cell size
 *
 * @param none
 * @return none
 */
static void test_radius(void) {
  spatial_t s;
  spatial_init(&s);
  spatial_insert(&s, 0, (Vector2){0, 0});
  spatial_insert(&s, 1, (Vector2){20, 0});
  spatial_insert(&s, 2, (Vector2){40, 0});
  assert(has2(spatial_query(&s, (Vector2){0, 0}, 25.0f, out, 16), 0, 1));
}

/**
 * @brief The result capacity is respected
 *
 * @param none
 * @return none
 */
static void test_max(void) {
  spatial_t s;
  spatial_init(&s);
  for (int i = 0; i < 5; ++i)
    spatial_insert(&s, i, (Vector2){(float)i, 0});
  assert(spatial_query(&s, (Vector2){0, 0}, 10.0f, out, 2) == 2);
}

/**
 * @brief Insertion stops at SPATIAL_MAX
 *
 * @param none
 * @return none
 */
static void test_capacity(void) {
  spatial_t s;
  spatial_init(&s);
  for (int i = 0; i < SPATIAL_MAX; ++i)
    assert(spatial_insert(&s, i, (Vector2){0, 0}));
  assert(!spatial_insert(&s, 0, (Vector2){0, 0}));
}

/**
 * @brief Next number from a small repeatable generator
 *
 * @param n upper limit
 * @return whole number from 0 to n - 1
 */
static float next_below(unsigned n) {
  static unsigned seed = 42u;
  seed = seed * 1664525u + 1013904223u;
  return (float)((seed >> 8) % n);
}

/**
 * @brief Spread the cloud over an 800x450 area around the origin
 *
 * @param none
 * @return none
 */
static void scatter(void) {
  for (int i = 0; i < CLOUD; ++i) {
    cloud[i].x = next_below(800u) - 400.0f;
    cloud[i].y = next_below(450u) - 225.0f;
  }
}

/**
 * @brief Count neighbours of one point the slow, certain way
 *
 * @param p center
 * @param r radius
 * @return points within r, including the point itself
 */
static int count_slow(Vector2 p, float r) {
  int n = 0;
  for (int i = 0; i < CLOUD; ++i) {
    float dx = cloud[i].x - p.x, dy = cloud[i].y - p.y;
    n += dx * dx + dy * dy <= r * r;
  }
  return n;
}

/**
 * @brief Compare every point's query with the slow count
 *
 * @param s filled hash
 * @param r radius
 * @return none
 */
static void compare(spatial_t *s, float r) {
  for (int i = 0; i < CLOUD; ++i)
    assert(spatial_query(s, cloud[i], r, many, SPATIAL_MAX) ==
           count_slow(cloud[i], r));
}

/**
 * @brief No item is missed or counted twice, even when cells share a bucket
 *
 * @param none
 * @return none
 */
static void test_against_slow(void) {
  static spatial_t s;
  scatter(), spatial_init(&s);
  for (int i = 0; i < CLOUD; ++i)
    assert(spatial_insert(&s, i, cloud[i]));
  compare(&s, 10.0f), compare(&s, 36.0f), compare(&s, 150.0f);
}

int main(void) {
  test_empty(), test_one(), test_far();
  test_negative(), test_radius(), test_max(), test_capacity();
  test_against_slow();
  return 0;
}
