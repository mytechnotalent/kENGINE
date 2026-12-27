/**
 * @file pipeline_test.c
 * @brief Tests of the art files against the code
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

#include "pipeline.h"
#include <assert.h>
#include <string.h>

// Path used for broken images.
#define PATH "build/test.png"

/**
 * @brief Whether an asset should have this size
 *
 * @param a asset
 * @param w width
 * @param h height
 * @return true when the metadata says so
 */
static bool size_is(art_t a, int w, int h) {
  pipeline_t p;
  int pw, ph;
  pipeline_init(&p);
  pipeline_size(&p, a, &pw, &ph);
  return pw == w && ph == h;
}

/**
 * @brief The metadata promises the locked sizes of the plan
 *
 * @param none
 * @return none
 */
static void test_sizes(void) {
  assert(size_is(ART_TILES, 519, 261) && size_is(ART_ENEMY, 1024, 512));
  assert(size_is(ART_WEAPON, 2048, 256) && size_is(ART_HUD, 128, 32));
  assert(size_is(ART_ICON, 64, 64) && size_is(ART_CURSOR, 32, 32));
  assert(size_is(ART_COUNT, 0, 0));
}

/**
 * @brief Every committed file passes
 *
 * @param none
 * @return none
 */
static void test_files(void) {
  pipeline_t p;
  pipeline_init(&p);
  for (int a = 0; a < ART_COUNT; ++a)
    assert(pipeline_ok(&p, (art_t)a));
  assert(pipeline_count(&p) == 7);
}

/**
 * @brief Make a 32x32 image of one color with one pixel changed
 *
 * @param fill main color
 * @param dot color of the pixel at (31, 31)
 * @return none
 */
static void export_image(Color fill, Color dot) {
  Image img = GenImageColor(32, 32, fill);
  ImageDrawPixel(&img, 31, 31, dot);
  assert(ExportImage(img, PATH));
  UnloadImage(img);
}

/**
 * @brief A good image passes; a wrong size or a missing file fails
 *
 * @param none
 * @return none
 */
static void test_size_check(void) {
  pipeline_t p;
  pipeline_init(&p), export_image(BLACK, WHITE);
  assert(pipeline_image_ok(&p, PATH, 32, 32));
  assert(!pipeline_image_ok(&p, PATH, 32, 33));
  assert(!pipeline_image_ok(&p, "build/none.png", 32, 32));
}

/**
 * @brief One pixel that is almost white is enough to fail
 *
 * @param none
 * @return none
 */
static void test_color_check(void) {
  pipeline_t p;
  pipeline_init(&p), export_image(BLACK, (Color){254, 255, 255, 255});
  assert(!pipeline_image_ok(&p, PATH, 32, 32));
}

/**
 * @brief A changed palette entry makes its check and the count fail
 *
 * @param none
 * @return none
 */
static void test_palette(void) {
  pipeline_t p;
  pipeline_init(&p);
  p.palette.colors[5] = (Color){1, 2, 3, 255};
  assert(!pipeline_ok(&p, ART_PALETTE) && pipeline_count(&p) < 7);
}

/**
 * @brief Paths are known for assets only
 *
 * @param none
 * @return none
 */
static void test_path(void) {
  assert(strcmp(pipeline_path(ART_ENEMY), "assets/imp.png") == 0);
  assert(strcmp(pipeline_path(ART_COUNT), "") == 0);
}

int main(void) {
  SetTraceLogLevel(LOG_ERROR);
  test_sizes(), test_files(), test_size_check(), test_color_check(),
      test_palette(), test_path();
  return 0;
}
