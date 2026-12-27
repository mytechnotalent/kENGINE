/**
 * @file atlas_test.c
 * @brief Headless tests for the glyph atlas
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

#include "atlas.h"
#include <assert.h>

// Glyph pictures for "A", "B" and "?".
static GlyphInfo font[3];
// Atlas under test.
static atlas_t atlas;

/**
 * @brief Make three small one-color glyph pictures
 *
 * @param none
 * @return none
 */
static void make_font(void) {
  font[0] = (GlyphInfo){'A', 0, 1, 0, GenImageColor(6, 8, WHITE)};
  font[1] = (GlyphInfo){'B', 1, 0, 9, GenImageColor(5, 7, RED)};
  font[2] = (GlyphInfo){'?', 0, 0, 0, GenImageColor(4, 8, BLUE)};
}

/**
 * @brief Alpha of one atlas pixel
 *
 * @param x column
 * @param y row
 * @return 0 for empty, 255 for solid
 */
static int alpha_at(int x, int y) { return GetImageColor(atlas.image, x, y).a; }

/**
 * @brief Glyph pictures land in their own cells with a gap between
 *
 * @param none
 * @return none
 */
static void test_cells(void) {
  assert(atlas_build(&atlas, font, 3));
  assert(atlas.packer.count == 3);
  assert(atlas_glyph(&atlas, 'A')->cell.x == 0.0f);
  assert(atlas_glyph(&atlas, 'B')->cell.x == 7.0f);
  assert(alpha_at(5, 7) == 255 && alpha_at(6, 0) == 0);
  assert(GetImageColor(atlas.image, 7, 0).r == RED.r);
}

/**
 * @brief The advance comes from the font, or from the picture's width
 *
 * @param none
 * @return none
 */
static void test_metrics(void) {
  assert(atlas_glyph(&atlas, 'A')->advance == 6.0f);
  assert(atlas_glyph(&atlas, 'B')->advance == 9.0f);
  assert(atlas_glyph(&atlas, 'A')->offset.y == 1.0f);
}

/**
 * @brief Unknown characters fall back to the question mark
 *
 * @param none
 * @return none
 */
static void test_unknown(void) {
  const glyph_t *q = atlas_glyph(&atlas, '?');
  assert(atlas_glyph(&atlas, '\n') == q && atlas_glyph(&atlas, (char)200) == q);
}

/**
 * @brief Width adds the advances and the gaps between them
 *
 * @param none
 * @return none
 */
static void test_measure(void) {
  assert(atlas_measure(&atlas, "AB", 0) == 0.0f);
  assert(atlas_measure(&atlas, "AB", 1) == 6.0f);
  assert(atlas_measure(&atlas, "AB", 2) == 16.0f);
}

/**
 * @brief Build an atlas from one picture wider than the atlas
 *
 * @param value character the picture stands for
 * @param stored receives how many glyphs were packed
 * @return result of atlas_build
 */
static bool build_wide(int value, int *stored) {
  atlas_t a;
  GlyphInfo wide = {value, 0, 0, 0, GenImageColor(ATLAS_SIZE + 1, 8, WHITE)};
  bool ok = atlas_build(&a, &wide, 1);
  *stored = a.packer.count;
  atlas_free(&a), UnloadImage(wide.image);
  return ok;
}

/**
 * @brief Too large glyphs are refused, unwanted characters skipped
 *
 * @param none
 * @return none
 */
static void test_refuse(void) {
  int stored = -1;
  assert(!build_wide('A', &stored) && stored == 0);
  assert(build_wide(300, &stored) && stored == 0);
}

int main(void) {
  make_font();
  test_cells(), test_metrics(), test_unknown(), test_measure(), test_refuse();
  atlas_free(&atlas);
  for (int i = 0; i < 3; ++i)
    UnloadImage(font[i].image);
  return 0;
}
