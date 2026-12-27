/**
 * @file cycle_test.c
 * @brief Tests for palette cycling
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

#include "cycle.h"
#include <assert.h>
#include <string.h>

// 8-entry test palette.
static unsigned char pal[8 * 4];

/**
 * @brief Fill the palette with its index in red
 *
 * @param none
 * @return none
 */
static void fill(void) {
  for (int i = 0; i < 8; ++i)
    pal[i * 4] = (unsigned char)i, pal[i * 4 + 3] = 255;
}

/**
 * @brief Adding validates and caps
 *
 * @param none
 * @return none
 */
static void test_add(void) {
  cycles_t c;
  cycles_init(&c);
  assert(cycles_add(&c, 1, 3, 1.0f));
  assert(!cycles_add(&c, 1, 1, 1.0f));
  assert(!cycles_add(&c, -1, 3, 1.0f));
}

/**
 * @brief Adding stops at capacity
 *
 * @param none
 * @return none
 */
static void test_add_caps(void) {
  cycles_t c;
  cycles_init(&c);
  for (int i = 0; i < CYCLE_MAX; ++i)
    cycles_add(&c, 0, 2, 1.0f);
  assert(c.count == CYCLE_MAX);
}

/**
 * @brief A palette with one range cycled once
 *
 * @param c cycle set
 * @return none
 */
static void shifted(cycles_t *c) {
  cycles_init(c);
  cycles_add(c, 1, 3, 1.0f);
  fill();
  cycles_apply(pal, 8, c, 1.0f);
}

/**
 * @brief A shift rotates the range and leaves the rest alone
 *
 * @param none
 * @return none
 */
static void test_shift(void) {
  cycles_t c;
  shifted(&c);
  assert(pal[0] == 0 && pal[4] == 2 && pal[8] == 3 && pal[12] == 1);
  assert(pal[16] == 4);
}

/**
 * @brief A full range shift changes nothing
 *
 * @param none
 * @return none
 */
static void test_full(void) {
  cycles_t c;
  cycles_init(&c);
  cycles_add(&c, 1, 3, 1.0f);
  fill();
  cycles_apply(pal, 8, &c, 3.0f);
  assert(pal[4] == 1 && pal[8] == 2 && pal[12] == 3);
}

/**
 * @brief A negative speed rotates the other way
 *
 * @param none
 * @return none
 */
static void test_reverse(void) {
  cycles_t c;
  cycles_init(&c);
  cycles_add(&c, 1, 3, -1.0f);
  fill();
  cycles_apply(pal, 8, &c, 1.0f);
  assert(pal[4] == 3 && pal[8] == 1 && pal[12] == 2);
}

/**
 * @brief Two ranges move independently
 *
 * @param none
 * @return none
 */
static void test_two(void) {
  cycles_t c;
  cycles_init(&c);
  cycles_add(&c, 1, 2, 1.0f), cycles_add(&c, 5, 2, 1.0f);
  fill();
  cycles_apply(pal, 8, &c, 1.0f);
  assert(pal[4] == 2 && pal[20] == 6 && pal[24] == 5);
}

/**
 * @brief A range longer than a palette is refused, the longest one works
 *
 * @param none
 * @return none
 */
static void test_long(void) {
  static unsigned char big[CYCLE_LONG * 4];
  cycles_t c;
  cycles_init(&c), big[4] = 9;
  assert(!cycles_add(&c, 0, CYCLE_LONG + 1, 1.0f));
  assert(cycles_add(&c, 0, CYCLE_LONG, 1.0f));
  cycles_apply(big, CYCLE_LONG, &c, 1.0f), assert(big[0] == 9);
}

int main(void) {
  test_add(), test_add_caps(), test_shift();
  test_full(), test_reverse(), test_two(), test_long();
  return 0;
}
