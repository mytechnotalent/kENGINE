/**
 * @file packer_test.c
 * @brief Tests for the shelf atlas packer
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

#include "packer.h"
#include <assert.h>

/**
 * @brief Whether two placed rectangles overlap
 *
 * @param a first
 * @param b second
 * @return true on overlap
 */
static bool overlap(const packed_t *a, const packed_t *b) {
  return a->x < b->x + b->w && b->x < a->x + a->w && a->y < b->y + b->h &&
         b->y < a->y + a->h;
}

/**
 * @brief Fill the atlas with mixed sizes
 *
 * @param p packer
 * @return none
 */
static void fill(packer_t *p) {
  for (int i = 0; i < 40; ++i)
    packer_add(p, i, 6 + i % 7, 5 + i % 5, 1);
}

/**
 * @brief The first rectangle starts at the origin
 *
 * @param none
 * @return none
 */
static void test_first(void) {
  packer_t p;
  packer_init(&p, 64, 64);
  assert(packer_add(&p, 7, 10, 8, 2));
  assert(p.items[0].x == 0 && p.items[0].y == 0);
  assert(p.items[0].id == 7 && p.items[0].w == 10);
}

/**
 * @brief The second rectangle sits after the first plus the gap
 *
 * @param none
 * @return none
 */
static void test_row(void) {
  packer_t p;
  packer_init(&p, 64, 64);
  packer_add(&p, 0, 10, 8, 2);
  packer_add(&p, 1, 10, 8, 2);
  assert(p.items[1].x == 12 && p.items[1].y == 0);
}

/**
 * @brief A rectangle that does not fit moves to a new shelf
 *
 * @param none
 * @return none
 */
static void test_wrap(void) {
  packer_t p;
  packer_init(&p, 20, 20);
  packer_add(&p, 0, 15, 5, 2);
  assert(packer_add(&p, 1, 10, 5, 2));
  assert(p.items[1].x == 0 && p.items[1].y == 7);
}

/**
 * @brief Rectangles larger than the atlas or empty are refused
 *
 * @param none
 * @return none
 */
static void test_oversize(void) {
  packer_t p;
  packer_init(&p, 16, 16);
  assert(!packer_add(&p, 0, 17, 4, 0));
  assert(!packer_add(&p, 0, 4, 17, 0));
  assert(!packer_add(&p, 0, 0, 4, 0));
}

/**
 * @brief A shelf that would pass the bottom is refused
 *
 * @param none
 * @return none
 */
static void test_height(void) {
  packer_t p;
  packer_init(&p, 20, 10);
  packer_add(&p, 0, 15, 5, 2);
  assert(!packer_add(&p, 1, 10, 5, 2));
}

/**
 * @brief Placed rectangles never overlap
 *
 * @param none
 * @return none
 */
static void test_no_overlap(void) {
  packer_t p;
  packer_init(&p, 64, 64);
  fill(&p);
  for (int i = 0; i < p.count; ++i)
    for (int k = i + 1; k < p.count; ++k)
      assert(!overlap(&p.items[i], &p.items[k]));
}

/**
 * @brief A tiny atlas fills completely and reports its area
 *
 * @param none
 * @return none
 */
static void test_full(void) {
  packer_t p;
  packer_init(&p, 16, 16);
  int placed = 0;
  while (packer_add(&p, placed, 8, 8, 0))
    ++placed;
  assert(placed == 4 && packer_used(&p) == 256);
}

/**
 * @brief A refused rectangle leaves the open shelf usable
 *
 * @param none
 * @return none
 */
static void test_refuse_keeps_shelf(void) {
  packer_t p;
  packer_init(&p, 20, 10);
  assert(packer_add(&p, 0, 10, 10, 0));
  assert(!packer_add(&p, 1, 15, 10, 0));
  assert(packer_add(&p, 2, 10, 10, 0));
  assert(p.items[1].x == 10 && p.items[1].y == 0);
}

int main(void) {
  test_first(), test_row(), test_wrap();
  test_oversize(), test_height();
  test_no_overlap(), test_full(), test_refuse_keeps_shelf();
  return 0;
}
