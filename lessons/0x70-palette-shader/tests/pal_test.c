/**
 * @file pal_test.c
 * @brief Tests for the palette texture data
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

#include "pal.h"
#include <assert.h>
#include <string.h>

// Palette data used by the tests.
static unsigned char rgba[PAL_SIZE * 4];
// Two base colors.
static const Color BASE[2] = {{200, 100, 50, 255}, {0, 160, 90, 255}};

/**
 * @brief Building writes shaded entries for each base color
 *
 * @param none
 * @return none
 */
static void test_build(void) {
  assert(pal_build(rgba, BASE, 2) == 2);
  assert(rgba[0] == 200 && rgba[1] == 100);
  assert(rgba[3] == 255);
  int last = PAL_SHADES - 1;
  assert(rgba[last * 4] == 0 && rgba[last * 4 + 3] == 255);
  assert(rgba[PAL_SHADES * 4 + 1] == 160);
}

/**
 * @brief More base colors than fit are capped
 *
 * @param none
 * @return none
 */
static void test_cap(void) {
  static const Color many[PAL_BASE + 1];
  assert(pal_build(rgba, many, PAL_BASE + 1) == PAL_BASE);
}

/**
 * @brief Rebuild the palette and copy its first entry
 *
 * @param first receives four bytes
 * @return none
 */
static void snapshot(unsigned char *first) {
  pal_build(rgba, BASE, 2);
  memcpy(first, rgba, 4);
}

/**
 * @brief Rotating moves shades within a row and back
 *
 * @param none
 * @return none
 */
static void test_rotate(void) {
  unsigned char before[4];
  snapshot(before);
  pal_rotate(rgba, 1);
  assert(memcmp(rgba, before, 4) != 0);
  pal_rotate(rgba, -1);
  assert(memcmp(rgba, before, 4) == 0);
}

/**
 * @brief A full row rotation wraps to the start
 *
 * @param none
 * @return none
 */
static void test_rotate_wrap(void) {
  unsigned char before[4];
  snapshot(before);
  pal_rotate(rgba, PAL_SHADES);
  assert(memcmp(rgba, before, 4) == 0);
}

/**
 * @brief Swapping exchanges two entries
 *
 * @param none
 * @return none
 */
static void test_swap(void) {
  pal_build(rgba, BASE, 2);
  unsigned char a[4], b[4];
  memcpy(a, rgba, 4);
  memcpy(b, rgba + 5 * 4, 4);
  pal_swap(rgba, 0, 5);
  assert(memcmp(rgba, b, 4) == 0 && memcmp(rgba + 5 * 4, a, 4) == 0);
}

/**
 * @brief Bad indices leave the palette alone
 *
 * @param none
 * @return none
 */
static void test_swap_rejects(void) {
  pal_build(rgba, BASE, 2);
  unsigned char first[4];
  memcpy(first, rgba, 4);
  pal_swap(rgba, -1, 2);
  assert(memcmp(rgba, first, 4) == 0);
}

int main(void) {
  test_build(), test_cap();
  test_rotate(), test_rotate_wrap();
  test_swap(), test_swap_rejects();
  return 0;
}
