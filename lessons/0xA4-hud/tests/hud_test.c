/**
 * @file hud_test.c
 * @brief Tests for the HUD layout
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

#include "hud.h"
#include "raylib.h"
#include <assert.h>

// Regions and icons of a layout together.
#define BOXES 8

/**
 * @brief Whether a box lies on the screen
 *
 * @param r box
 * @param w screen width
 * @param h screen height
 * @return true when all of it does
 */
static bool on_screen(hud_rect_t r, int w, int h) {
  return r.x >= 0 && r.y >= 0 && r.x + r.w <= w && r.y + r.h <= h;
}

/**
 * @brief Whether two boxes share a pixel
 *
 * @param a first box
 * @param b second box
 * @return true when they do
 */
static bool overlap(hud_rect_t a, hud_rect_t b) {
  return a.x < b.x + b.w && b.x < a.x + a.w && a.y < b.y + b.h &&
         b.y < a.y + a.h;
}

/**
 * @brief Collect the regions and their icons
 *
 * @param box receives BOXES boxes
 * @param w screen width
 * @param h screen height
 * @return none
 */
static void collect(hud_rect_t *box, int w, int h) {
  hud_layout_t l;
  hud_layout_init(&l, w, h);
  box[0] = l.health, box[1] = l.armor, box[2] = l.ammo, box[3] = l.score;
  for (int i = 0; i < 4; ++i)
    box[4 + i] = hud_icon(&box[i]);
}

/**
 * @brief Whether a box is free of all boxes before it
 *
 * @param box boxes
 * @param i box number
 * @return true when it touches none
 */
static bool is_free(const hud_rect_t *box, int i) {
  for (int j = 0; j < i; ++j)
    if (overlap(box[i], box[j]))
      return false;
  return true;
}

/**
 * @brief Everything is on the screen and nothing overlaps
 *
 * @param w screen width
 * @param h screen height
 * @return none
 */
static void check_layout(int w, int h) {
  hud_rect_t box[BOXES];
  collect(box, w, h);
  for (int i = 0; i < BOXES; ++i)
    assert(on_screen(box[i], w, h) && is_free(box, i));
}

/**
 * @brief The icon sits 8 pixels to the left on the same middle line
 *
 * @param none
 * @return none
 */
static void test_icon(void) {
  hud_rect_t bar = hud_rect(50, 376, 200, 12), i = hud_icon(&bar);
  assert(i.x == 10 && i.y == 366 && i.w == 32 && i.h == 32);
}

/**
 * @brief Left and top edges are inside, right and bottom edges are not
 *
 * @param none
 * @return none
 */
static void test_contains(void) {
  hud_rect_t r = hud_rect(10, 20, 30, 40);
  assert(hud_contains(&r, 25, 40));
  assert(hud_contains(&r, 10, 20) && hud_contains(&r, 39, 59));
  assert(!hud_contains(&r, 9, 40) && !hud_contains(&r, 40, 40));
  assert(!hud_contains(&r, 25, 19) && !hud_contains(&r, 25, 60));
}

/**
 * @brief The strip holds four icons of 32x32
 *
 * @param none
 * @return none
 */
static void test_image(void) {
  Image img = LoadImage("assets/hud.png");
  assert(img.width == 4 * HUD_ICON && img.height == HUD_ICON);
  UnloadImage(img);
}

int main(void) {
  SetTraceLogLevel(LOG_WARNING);
  check_layout(800, 450), check_layout(1280, 720), check_layout(640, 360);
  test_icon(), test_contains(), test_image();
  return 0;
}
