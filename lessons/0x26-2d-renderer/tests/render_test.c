/**
 * @file render_test.c
 * @brief Tests for the sprite list and the 2D camera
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

#include "rlist.h"
#include "view2d.h"
#include <assert.h>
#include <math.h>
#include <stddef.h>

// Tolerance for float comparisons.
#define EPS 0.001f

/**
 * @brief A list starts empty and rejects out-of-range reads
 *
 * @param none
 * @return none
 */
static void test_list_empty(void) {
  rlist_t l;
  rlist_init(&l);
  assert(rlist_count(&l) == 0);
  assert(rlist_at(&l, 0) == NULL);
}

/**
 * @brief Pushed sprites keep their order until sorted
 *
 * @param none
 * @return none
 */
static void test_list_push(void) {
  rlist_t l;
  rlist_init(&l);
  assert(rlist_push(&l, (sprite_t){{0, 0, 10, 10}, RED, 2}));
  assert(rlist_push(&l, (sprite_t){{0, 0, 10, 10}, BLUE, 1}));
  assert(rlist_count(&l) == 2);
  assert(rlist_at(&l, 0)->layer == 2);
}

/**
 * @brief Fill a list with three sprites, two on layer 1 and one on 0
 *
 * @param l list
 * @return none
 */
static void fill_list(rlist_t *l) {
  rlist_init(l);
  rlist_push(l, (sprite_t){{0, 0, 1, 1}, (Color){1, 0, 0, 255}, 1});
  rlist_push(l, (sprite_t){{0, 0, 1, 1}, (Color){2, 0, 0, 255}, 1});
  rlist_push(l, (sprite_t){{0, 0, 1, 1}, (Color){3, 0, 0, 255}, 0});
}

/**
 * @brief Sorting orders by layer and keeps ties stable
 *
 * @param none
 * @return none
 */
static void test_list_sort(void) {
  rlist_t l;
  fill_list(&l);
  rlist_sort(&l);
  assert(rlist_at(&l, 0)->color.r == 3);
  assert(rlist_at(&l, 1)->color.r == 1 && rlist_at(&l, 2)->color.r == 2);
}

/**
 * @brief The list stops at its capacity
 *
 * @param none
 * @return none
 */
static void test_list_full(void) {
  rlist_t l;
  rlist_init(&l);
  for (int i = 0; i < RLIST_MAX; ++i)
    assert(rlist_push(&l, (sprite_t){{0, 0, 1, 1}, WHITE, i}));
  assert(!rlist_push(&l, (sprite_t){{0, 0, 1, 1}, WHITE, 0}));
}

/**
 * @brief World points map to screen through the center and zoom
 *
 * @param none
 * @return none
 */
static void test_to_screen(void) {
  view2d_t v = {{0, 0}, 2.0f};
  Vector2 p = view2d_to_screen(&v, (Vector2){10, 10}, (Vector2){400, 225});
  assert(fabsf(p.x - 420.0f) < EPS && fabsf(p.y - 245.0f) < EPS);
}

/**
 * @brief Screen and world conversions round-trip
 *
 * @param none
 * @return none
 */
static void test_roundtrip(void) {
  view2d_t v = {{120, -80}, 1.5f};
  Vector2 c = {400, 225};
  Vector2 s = view2d_to_screen(&v, (Vector2){-30, 60}, c);
  Vector2 w = view2d_to_world(&v, s, c);
  assert(fabsf(w.x + 30.0f) < EPS && fabsf(w.y - 60.0f) < EPS);
}

/**
 * @brief Zoom clamps at both ends
 *
 * @param none
 * @return none
 */
static void test_zoom(void) {
  assert(view2d_clamp_zoom(0.1f, 0.25f, 4.0f) == 0.25f);
  assert(view2d_clamp_zoom(9.0f, 0.25f, 4.0f) == 4.0f);
  assert(view2d_clamp_zoom(2.0f, 0.25f, 4.0f) == 2.0f);
}

int main(void) {
  test_list_empty(), test_list_push();
  test_list_sort(), test_list_full();
  test_to_screen(), test_roundtrip(), test_zoom();
  return 0;
}
