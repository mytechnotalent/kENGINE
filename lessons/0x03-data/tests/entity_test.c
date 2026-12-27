/**
 * @file entity_test.c
 * @brief Regression tests for the entity array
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

#include "entity.h"
#include <assert.h>
#include <stddef.h>

// Bounds used by every test.
static const Rectangle BOUNDS = {20.0f, 20.0f, 760.0f, 410.0f};

/**
 * @brief Whether a value is inside a range
 *
 * @param v value
 * @param lo lower bound
 * @param hi upper bound
 * @return true when lo <= v <= hi
 */
static bool inside(float v, float lo, float hi) { return v >= lo && v <= hi; }

/**
 * @brief Assert that every live entity is inside BOUNDS
 *
 * @param none
 * @return none
 */
static void assert_all_inside(void) {
  for (int i = 0; i < entity_count(); ++i) {
    const entity_t *e = entity_at(i);
    assert(inside(e->pos.x, BOUNDS.x, BOUNDS.x + BOUNDS.width));
    assert(inside(e->pos.y, BOUNDS.y, BOUNDS.y + BOUNDS.height));
  }
}

/**
 * @brief Spawning in the corners must not trap an entity outside
 *
 * @param none
 * @return none
 */
static void test_corner_spawn(void) {
  entity_reset();
  entity_spawn((Vector2){0.0f, 0.0f});
  entity_spawn((Vector2){799.0f, 449.0f});
  entity_update(1.0f / 60.0f, BOUNDS);
  assert_all_inside();
}

/**
 * @brief The array must never exceed its capacity
 *
 * @param none
 * @return none
 */
static void test_capacity(void) {
  entity_reset();
  for (int i = 0; i < MAX_ENTITIES + 10; ++i)
    entity_spawn((Vector2){100.0f, 100.0f});
  assert(entity_count() == MAX_ENTITIES);
}

/**
 * @brief Reset must empty the array
 *
 * @param none
 * @return none
 */
static void test_reset(void) {
  entity_spawn((Vector2){100.0f, 100.0f});
  entity_reset();
  assert(entity_count() == 0);
}

/**
 * @brief A thousand frames must stay inside the bounds
 *
 * @param none
 * @return none
 */
static void test_long_run(void) {
  entity_reset();
  entity_spawn((Vector2){400.0f, 200.0f});
  for (int i = 0; i < 1000; ++i)
    entity_update(1.0f / 60.0f, BOUNDS);
  assert_all_inside();
}

/**
 * @brief The accessor must reject out-of-range indices
 *
 * @param none
 * @return none
 */
static void test_access(void) {
  entity_reset();
  assert(entity_at(0) == NULL);
  entity_spawn((Vector2){100.0f, 100.0f});
  assert(entity_at(0) != NULL);
  assert(entity_at(1) == NULL);
}

int main(void) {
  test_corner_spawn();
  test_capacity();
  test_reset();
  test_long_run();
  test_access();
  return 0;
}
