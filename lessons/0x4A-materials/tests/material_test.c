/**
 * @file material_test.c
 * @brief Tests for material state and draw sorting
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

#include "material.h"
#include <assert.h>

/**
 * @brief Equality checks every field
 *
 * @param none
 * @return none
 */
static void test_equal(void) {
  material_t a = material_make(1, 2, 0, true, WHITE);
  assert(material_equal(a, material_make(1, 2, 0, true, WHITE)));
  assert(!material_equal(a, material_make(2, 2, 0, true, WHITE)));
  assert(!material_equal(a, material_make(1, 3, 0, true, WHITE)));
  assert(!material_equal(a, material_make(1, 2, 1, true, WHITE)));
  assert(!material_equal(a, material_make(1, 2, 0, false, WHITE)));
}

/**
 * @brief Ordering is lexicographic over the fields
 *
 * @param none
 * @return none
 */
static void test_less(void) {
  material_t a = material_make(0, 9, 0, true, WHITE);
  material_t b = material_make(1, 0, 0, true, WHITE);
  assert(material_less(a, b) && !material_less(b, a));
  assert(!material_less(a, a));
  assert(material_less(material_make(0, 0, 0, true, WHITE),
                       material_make(0, 0, 0, false, WHITE)) == false);
}

/**
 * @brief Add one draw with a given shader
 *
 * @param items draws
 * @param i index
 * @param shader shader id
 * @param id original id
 * @return none
 */
static void add(draw_t *items, int i, int shader, int id) {
  items[i] = (draw_t){material_make(shader, 0, 0, true, WHITE), {0}, 1, id};
}

/**
 * @brief Sorting groups materials and keeps order inside a group
 *
 * @param none
 * @return none
 */
static void test_sort(void) {
  draw_t items[4];
  add(items, 0, 1, 0), add(items, 1, 0, 1);
  add(items, 2, 1, 2), add(items, 3, 0, 3);
  draws_sort(items, 4);
  assert(items[0].id == 1 && items[1].id == 3);
  assert(items[2].id == 0 && items[3].id == 2);
}

/**
 * @brief Batch counting follows material changes
 *
 * @param none
 * @return none
 */
static void test_batches(void) {
  draw_t items[3] = {{material_make(0, 0, 0, true, WHITE), {0}, 1, 0},
                     {material_make(0, 0, 0, true, WHITE), {0}, 1, 1},
                     {material_make(1, 0, 0, true, WHITE), {0}, 1, 2}};
  assert(draws_batches(items, 0) == 0);
  assert(draws_batches(items, 1) == 1);
  assert(draws_batches(items, 3) == 2);
}

/**
 * @brief Tint multiplies and clamps
 *
 * @param none
 * @return none
 */
static void test_shade(void) {
  Color c = {200, 100, 50, 255};
  assert(material_shade(material_make(0, 0, 0, true, WHITE), c).r == 200);
  Color half = material_shade(
      material_make(0, 0, 0, true, (Color){128, 128, 128, 255}), c);
  assert(half.r > 90 && half.r < 110);
}

/**
 * @brief Tint does not break a batch
 *
 * @param none
 * @return none
 */
static void test_batch_key(void) {
  draw_t items[4];
  for (int i = 0; i < 4; ++i)
    items[i] =
        (draw_t){material_make(1, 1, 0, true, i % 2 ? RED : BLUE), {0}, 1, i};
  assert(draws_batches(items, 4) == 1);
}

/**
 * @brief A two-digit texture id does not spill into the shader field
 *
 * @param none
 * @return none
 */
static void test_large_ids(void) {
  material_t a = material_make(0, 10, 0, true, WHITE);
  material_t b = material_make(1, 0, 0, true, WHITE);
  assert(material_less(a, b) && !material_less(b, a));
}

int main(void) {
  test_batch_key(), test_large_ids();
  test_equal(), test_less();
  test_sort(), test_batches(), test_shade();
  return 0;
}
