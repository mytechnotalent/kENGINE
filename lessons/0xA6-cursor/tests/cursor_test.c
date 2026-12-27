/**
 * @file cursor_test.c
 * @brief Tests for the cursor and its hotspot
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

#include "cursor.h"
#include "raylib.h"
#include <assert.h>

/**
 * @brief The 32x32 arrow with its tip at (2, 2), moved and clamped to 100x100
 *
 * @param x screen x
 * @param y screen y
 * @return cursor
 */
static cursor_t point_at(int x, int y) {
  cursor_t c;
  cursor_init(&c, 32, 32, 2, 2);
  cursor_move(&c, x, y);
  cursor_clamp(&c, 100, 100);
  return c;
}

/**
 * @brief The image is drawn so that the tip lies on the pointed pixel
 *
 * @param none
 * @return none
 */
static void test_hotspot(void) {
  cursor_t c = point_at(50, 60);
  assert(cursor_x(&c) == 50 && cursor_y(&c) == 60);
  assert(cursor_left(&c) == 48 && cursor_top(&c) == 58);
}

/**
 * @brief Every screen pixel can be pointed at, corners included
 *
 * @param none
 * @return none
 */
static void test_clamp(void) {
  cursor_t far = point_at(1000, 1000), near = point_at(-5, -5);
  assert(cursor_x(&far) == 99 && cursor_y(&far) == 99);
  assert(cursor_x(&near) == 0 && cursor_y(&near) == 0);
  assert(cursor_left(&near) == -2 && cursor_top(&near) == -2);
}

/**
 * @brief Bad sizes become one pixel and the hotspot stays in the image
 *
 * @param none
 * @return none
 */
static void test_bad(void) {
  cursor_t c;
  cursor_init(&c, 0, 0, 5, -5);
  assert(c.w == 1 && c.h == 1 && c.hot_x == 0 && c.hot_y == 0);
  cursor_init(&c, 8, 8, 9, 3);
  assert(c.hot_x == 7 && c.hot_y == 3);
}

/**
 * @brief The hotspot is the first solid pixel of the arrow
 *
 * @param none
 * @return none
 */
static void test_image(void) {
  Image img = LoadImage("assets/cursor.png");
  assert(img.width == 32 && img.height == 32);
  assert(GetImageColor(img, 2, 2).a == 255);
  assert(GetImageColor(img, 1, 1).a == 0);
  UnloadImage(img);
}

int main(void) {
  SetTraceLogLevel(LOG_WARNING);
  test_hotspot(), test_clamp(), test_bad(), test_image();
  return 0;
}
