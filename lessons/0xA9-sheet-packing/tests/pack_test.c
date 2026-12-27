/**
 * @file pack_test.c
 * @brief Tests for sheet packing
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

#include "pack.h"
#include <assert.h>
#include <stdbool.h>

/**
 * @brief A fresh packer is empty
 *
 * @param none
 * @return none
 */
static void test_init(void) {
  packer_t p;
  packer_init(&p, 100, 100);
  assert(packer_count(&p) == 0);
}

/**
 * @brief The first rect starts at the origin
 *
 * @param none
 * @return none
 */
static void test_first(void) {
  packer_t p;
  packer_init(&p, 100, 100);
  assert(packer_add(&p, 10, 10));
  pack_rect_t r = packer_rect(&p, 0);
  assert(r.x == 0 && r.y == 0);
}

/**
 * @brief A second rect moves along the row
 *
 * @param none
 * @return none
 */
static void test_row(void) {
  packer_t p;
  packer_init(&p, 100, 100);
  packer_add(&p, 10, 10);
  packer_add(&p, 10, 10);
  pack_rect_t r = packer_rect(&p, 1);
  assert(r.x > 0 && r.y == 0);
}

/**
 * @brief Overflow returns false
 *
 * @param none
 * @return none
 */
static void test_overflow(void) {
  packer_t p;
  packer_init(&p, 10, 10);
  assert(!packer_add(&p, 100, 100));
  assert(packer_count(&p) == 0);
}

/**
 * @brief An invalid size is rejected
 *
 * @param none
 * @return none
 */
static void test_invalid(void) {
  packer_t p;
  packer_init(&p, 100, 100);
  assert(!packer_add(&p, 0, 10));
  assert(!packer_add(&p, 10, 0));
}

/**
 * @brief Out of range returns zero
 *
 * @param none
 * @return none
 */
static void test_range(void) {
  packer_t p;
  packer_init(&p, 100, 100);
  pack_rect_t r = packer_rect(&p, 5);
  assert(r.w == 0 && r.h == 0);
}

/**
 * @brief Whether two rectangles share a pixel
 *
 * @param a first
 * @param b second
 * @return true when they overlap
 */
static bool overlap(pack_rect_t a, pack_rect_t b) {
  return a.x < b.x + b.w && b.x < a.x + a.w && a.y < b.y + b.h &&
         b.y < a.y + a.h;
}

/**
 * @brief A full row continues below the tallest rectangle and the gap
 *
 * @param none
 * @return none
 */
static void test_wrap(void) {
  packer_t p;
  packer_init(&p, 100, 100);
  packer_add(&p, 60, 20);
  packer_add(&p, 60, 10);
  pack_rect_t r = packer_rect(&p, 1);
  assert(r.x == 0 && r.y == 20 + PACK_PAD);
}

/**
 * @brief Neighbours keep the same gap sideways
 *
 * @param none
 * @return none
 */
static void test_gap(void) {
  packer_t p;
  packer_init(&p, 100, 100);
  packer_add(&p, 10, 10);
  packer_add(&p, 10, 10);
  assert(packer_rect(&p, 1).x == 10 + PACK_PAD);
}

/**
 * @brief A rectangle wider than the atlas is refused
 *
 * @param none
 * @return none
 */
static void test_too_wide(void) {
  packer_t p;
  packer_init(&p, 50, 100);
  assert(!packer_add(&p, 51, 10));
  assert(packer_add(&p, 50, 10));
}

/**
 * @brief A refused rectangle does not move the next one
 *
 * @param none
 * @return none
 */
static void test_failed_add(void) {
  packer_t p;
  packer_init(&p, 100, 30);
  packer_add(&p, 40, 20);
  assert(!packer_add(&p, 70, 20));
  assert(packer_add(&p, 40, 20));
  assert(packer_rect(&p, 1).x == 40 + PACK_PAD && packer_rect(&p, 1).y == 0);
}

/**
 * @brief Check one rectangle against every earlier one
 *
 * @param p packer
 * @param i index
 * @return none
 */
static void check_apart(const packer_t *p, int i) {
  for (int j = 0; j < i; ++j)
    assert(!overlap(packer_rect(p, i), packer_rect(p, j)));
}

/**
 * @brief Rectangles of many sizes never overlap
 *
 * @param none
 * @return none
 */
static void test_apart(void) {
  packer_t p;
  packer_init(&p, 100, 100);
  for (int i = 0; i < 20; ++i)
    packer_add(&p, 10 + i * 7 % 30, 5 + i * 5 % 20);
  for (int i = 0; i < packer_count(&p); ++i)
    check_apart(&p, i);
}

int main(void) {
  test_init(), test_first(), test_row();
  test_overflow(), test_invalid(), test_range();
  test_wrap(), test_gap(), test_too_wide();
  test_failed_add(), test_apart();
  return 0;
}
