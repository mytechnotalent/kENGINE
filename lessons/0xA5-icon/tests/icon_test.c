/**
 * @file icon_test.c
 * @brief Tests for icon pixels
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

#include "icon.h"
#include <assert.h>

/**
 * @brief A fresh icon is blank
 *
 * @param none
 * @return none
 */
static void test_init(void) {
  icon_t i;
  icon_init(&i, 4, 4);
  assert(icon_count(&i) == 16);
  assert(icon_get(&i, 0, 0).a == 0);
}

/**
 * @brief Out-of-range sizes clamp to one
 *
 * @param none
 * @return none
 */
static void test_clamp(void) {
  icon_t i;
  icon_init(&i, 0, 1000);
  assert(i.w == 1 && i.h == 1);
}

/**
 * @brief Setting a pixel stores it
 *
 * @param none
 * @return none
 */
static void test_set(void) {
  icon_t i;
  icon_init(&i, 4, 4);
  icon_set(&i, 1, 2, MAROON);
  assert(icon_get(&i, 1, 2).r == MAROON.r);
}

/**
 * @brief Out-of-range writes are ignored
 *
 * @param none
 * @return none
 */
static void test_bounds(void) {
  icon_t i;
  icon_init(&i, 4, 4);
  icon_set(&i, 9, 9, MAROON);
  assert(icon_get(&i, 9, 9).a == 0);
}

/**
 * @brief Contains works
 *
 * @param none
 * @return none
 */
static void test_contains(void) {
  icon_t i;
  icon_init(&i, 4, 4);
  assert(icon_in_bounds(&i, 3, 3));
  assert(!icon_in_bounds(&i, 4, 4));
}

/**
 * @brief The committed icon loads: clear corner, dark edge and gold letter
 *
 * @param none
 * @return none
 */
static void test_load(void) {
  icon_t i;
  assert(icon_load(&i, "assets/icon.png"));
  assert(i.w == 64 && i.h == 64 && icon_get(&i, 0, 0).a == 0);
  assert(ColorIsEqual(icon_get(&i, 32, 0), BLACK));
  assert(ColorIsEqual(icon_get(&i, 20, 30), (Color){255, 170, 0, 255}));
}

/**
 * @brief A missing or oversized file leaves the icon as it was
 *
 * @param none
 * @return none
 */
static void test_load_bad(void) {
  icon_t i;
  icon_init(&i, 4, 4);
  Image big = GenImageColor(65, 65, RED);
  assert(ExportImage(big, "build/big.png")), UnloadImage(big);
  assert(!icon_load(&i, "build/none.png") && !icon_load(&i, "build/big.png"));
  assert(i.w == 4);
}

/**
 * @brief The view shares the pixels of the icon
 *
 * @param none
 * @return none
 */
static void test_image(void) {
  icon_t i;
  icon_init(&i, 4, 2);
  icon_set(&i, 3, 1, MAROON);
  Image img = icon_image(&i);
  assert(img.width == 4 && img.height == 2 && img.data == i.pixels);
  assert(ColorIsEqual(GetImageColor(img, 3, 1), MAROON));
}

int main(void) {
  SetTraceLogLevel(LOG_ERROR);
  test_init(), test_clamp(), test_set(), test_bounds();
  test_contains(), test_load(), test_load_bad(), test_image();
  return 0;
}
