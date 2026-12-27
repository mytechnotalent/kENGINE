/**
 * @file sprites_test.c
 * @brief Tests for the billboard list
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

#include "sprites.h"
#include <assert.h>

/**
 * @brief A new list is empty
 *
 * @param none
 * @return none
 */
static void test_init(void) {
  sprites_t s;
  sprites_init(&s);
  assert(s.count == 0);
}

/**
 * @brief Adding stops at SPRITES_MAX
 *
 * @param none
 * @return none
 */
static void test_capacity(void) {
  sprites_t s;
  sprites_init(&s);
  for (int i = 0; i < SPRITES_MAX; ++i)
    assert(sprites_add(&s, (sprite_t){{0, 0, 0}, 1.0f, WHITE, 0.0f}));
  assert(!sprites_add(&s, (sprite_t){{0, 0, 0}, 1.0f, WHITE, 0.0f}));
}

/**
 * @brief Distances are squared lengths to the eye
 *
 * @param none
 * @return none
 */
static void test_distance(void) {
  sprites_t s;
  sprites_init(&s);
  sprites_add(&s, (sprite_t){{3, 4, 0}, 1.0f, WHITE, 0.0f});
  sprites_update_dist(&s, (Vector3){0, 0, 0});
  assert(s.items[0].dist2 == 25.0f);
}

/**
 * @brief Sorting puts the farthest first
 *
 * @param none
 * @return none
 */
static void test_sort(void) {
  sprites_t s = {0};
  sprites_add(&s, (sprite_t){{0, 0, 1}, 1.0f, WHITE, 1.0f});
  sprites_add(&s, (sprite_t){{0, 0, 3}, 1.0f, WHITE, 9.0f});
  sprites_add(&s, (sprite_t){{0, 0, 2}, 1.0f, WHITE, 4.0f});
  sprites_sort(&s);
  assert(s.items[0].dist2 == 9.0f && s.items[1].dist2 == 4.0f);
}

/**
 * @brief Equal distances keep insertion order
 *
 * @param none
 * @return none
 */
static void test_stable(void) {
  sprites_t s;
  sprites_init(&s);
  sprites_add(&s, (sprite_t){{0, 0, 0}, 1.0f, RED, 4.0f});
  sprites_add(&s, (sprite_t){{0, 0, 0}, 1.0f, BLUE, 4.0f});
  sprites_sort(&s);
  assert(s.items[0].color.r == RED.r && s.items[1].color.b == BLUE.b);
}

/**
 * @brief Only sprites strictly in front pass
 *
 * @param none
 * @return none
 */
static void test_front(void) {
  Vector3 eye = {0, 0, 0}, fwd = {0, 0, -1};
  assert(sprites_in_front(&(sprite_t){{0, 0, -5}, 1, WHITE, 0}, eye, fwd));
  assert(!sprites_in_front(&(sprite_t){{0, 0, 5}, 1, WHITE, 0}, eye, fwd));
  assert(!sprites_in_front(&(sprite_t){{5, 0, 0}, 1, WHITE, 0}, eye, fwd));
}

int main(void) {
  test_init(), test_capacity();
  test_distance(), test_sort();
  test_stable(), test_front();
  return 0;
}
