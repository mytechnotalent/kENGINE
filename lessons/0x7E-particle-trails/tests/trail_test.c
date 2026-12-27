/**
 * @file trail_test.c
 * @brief Tests for position trails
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

#include "trail.h"
#include "raymath.h"
#include <assert.h>

// Tolerance for float comparisons.
#define EPS 0.001f

/**
 * @brief A new trail is empty and safe to index
 *
 * @param none
 * @return none
 */
static void test_init(void) {
  trail_t t;
  trail_init(&t);
  assert(trail_count(&t) == 0);
  assert(Vector2Equals(trail_at(&t, 0), (Vector2){0}));
}

/**
 * @brief Points come out oldest first
 *
 * @param none
 * @return none
 */
static void test_order(void) {
  trail_t t;
  trail_init(&t);
  trail_push(&t, (Vector2){1, 0}), trail_push(&t, (Vector2){2, 0});
  assert(trail_count(&t) == 2);
  assert(Vector2Equals(trail_at(&t, 0), (Vector2){1, 0}));
  assert(Vector2Equals(trail_at(&t, 1), (Vector2){2, 0}));
}

/**
 * @brief Fill a trail past its capacity
 *
 * @param t trail
 * @return none
 */
static void overflow(trail_t *t) {
  trail_init(t);
  for (int i = 0; i < 20; ++i)
    trail_push(t, (Vector2){(float)i, 0});
}

/**
 * @brief Overflow keeps the count at the maximum
 *
 * @param none
 * @return none
 */
static void test_overflow(void) {
  trail_t t;
  overflow(&t);
  assert(trail_count(&t) == TRAIL_MAX);
}

/**
 * @brief Overflow drops the oldest point
 *
 * @param none
 * @return none
 */
static void test_overflow_oldest(void) {
  trail_t t;
  overflow(&t);
  assert(fabsf(trail_at(&t, 0).x - 4.0f) < EPS);
  assert(fabsf(trail_at(&t, TRAIL_MAX - 1).x - 19.0f) < EPS);
}

/**
 * @brief Near points are skipped, far ones stored
 *
 * @param none
 * @return none
 */
static void test_min_dist(void) {
  trail_t t;
  trail_init(&t);
  assert(trail_push_if(&t, (Vector2){0, 0}, 5));
  assert(!trail_push_if(&t, (Vector2){1, 0}, 5));
  assert(trail_push_if(&t, (Vector2){10, 0}, 5));
  assert(trail_count(&t) == 2);
}

/**
 * @brief A trail of three points ten apart
 *
 * @param t trail
 * @param s segment buffer
 * @return number of segments
 */
static int three_points(trail_t *t, seg_t *s) {
  trail_init(t);
  for (int i = 0; i < 3; ++i)
    trail_push(t, (Vector2){(float)i * 10, 0});
  return trail_segments(t, s, TRAIL_MAX);
}

/**
 * @brief Segments connect consecutive points
 *
 * @param none
 * @return none
 */
static void test_segments(void) {
  trail_t t;
  seg_t s[TRAIL_MAX];
  assert(three_points(&t, s) == 2);
  assert(Vector2Equals(s[0].p0, (Vector2){0, 0}));
  assert(Vector2Equals(s[0].p1, (Vector2){10, 0}));
}

/**
 * @brief Segment alpha fades with age
 *
 * @param none
 * @return none
 */
static void test_segment_alpha(void) {
  trail_t t;
  seg_t s[TRAIL_MAX];
  three_points(&t, s);
  assert(fabsf(s[0].alpha - 0.5f) < EPS && fabsf(s[1].alpha - 1.0f) < EPS);
}

/**
 * @brief The capacity limits the segments written
 *
 * @param none
 * @return none
 */
static void test_segment_cap(void) {
  trail_t t;
  seg_t s[TRAIL_MAX];
  three_points(&t, s);
  assert(trail_segments(&t, s, 1) == 1);
}

int main(void) {
  test_init(), test_order();
  test_overflow(), test_overflow_oldest();
  test_min_dist(), test_segments();
  test_segment_alpha(), test_segment_cap();
  return 0;
}
