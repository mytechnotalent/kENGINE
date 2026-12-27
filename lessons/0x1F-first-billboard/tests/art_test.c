/**
 * @file art_test.c
 * @brief Tests for the generated images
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

#include "art.h"
#include <assert.h>

/**
 * @brief One frame is transparent on top and stands on the bottom row
 *
 * @param img sheet image
 * @param i frame index
 * @return none
 */
static void check_frame(Image img, int i) {
  int x = i * ART_FRAME + ART_FRAME / 2;
  assert(GetImageColor(img, x, 0).a == 0);
  assert(GetImageColor(img, x, ART_FRAME - 1).a == 255);
}

/**
 * @brief The sheet holds eight frames in one row
 *
 * @param none
 * @return none
 */
static void test_sheet(void) {
  Image img = art_sheet();
  assert(img.width == ART_FRAME * ART_FRAMES && img.height == ART_FRAME);
  for (int i = 0; i < ART_FRAMES; ++i)
    check_frame(img, i);
  UnloadImage(img);
}

/**
 * @brief The wall has mortar between bricks and shifts odd rows
 *
 * @param none
 * @return none
 */
static void test_bricks(void) {
  Image img = art_bricks();
  assert(img.height == 2 * img.width);
  assert(ColorIsEqual(GetImageColor(img, 0, 8), LIGHTGRAY));
  assert(!ColorIsEqual(GetImageColor(img, 0, 24), LIGHTGRAY));
  assert(ColorIsEqual(GetImageColor(img, 16, 24), LIGHTGRAY));
  UnloadImage(img);
}

int main(void) {
  test_sheet(), test_bricks();
  return 0;
}
