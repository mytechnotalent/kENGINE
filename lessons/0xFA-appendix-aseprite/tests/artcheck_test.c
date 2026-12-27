/**
 * @file artcheck_test.c
 * @brief Tests the sheet checker with good and damaged pictures
 * @author Kevin Thomas
 * @date December 26, 2026
 *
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

#include "artcheck.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

// Two frames of 4 x 2 pixels, side by side.
#define SHEET                                                                  \
  "{\"frames\":[{\"frame\":{\"x\":0,\"y\":0,\"w\":4,\"h\":2}},"                \
  "{\"frame\":{\"x\":4,\"y\":0,\"w\":4,\"h\":2}}],"                            \
  "\"meta\":{\"size\":{\"w\":8,\"h\":2}}}"

// Palette entry (3, 2, 0): 3 * 16 + 2 * 4.
#define GOLD_ENTRY 56

// What every test needs.
static ase_sheet_t sheet;
static palette_t palette;

/**
 * @brief Make a picture with one gold pixel in each frame, change one pixel and
 * check it
 *
 * @param a receives the findings
 * @param w width of the picture
 * @param x pixel to change in the first row
 * @param c its new color
 * @return result of the check
 */
static bool check_with(art_t *a, int w, int x, Color c) {
  Image img = GenImageColor(w, 2, BLANK);
  ImageDrawPixel(&img, 1, 1, (Color){255, 170, 0, 255});
  ImageDrawPixel(&img, 5, 0, (Color){255, 170, 0, 255});
  ImageDrawPixel(&img, x, 0, c);
  bool ok = art_check(a, &sheet, &img, &palette);
  return UnloadImage(img), ok;
}

/**
 * @brief A good sheet passes with exact numbers
 *
 * @param none
 * @return none
 */
static void test_good(void) {
  art_t a;
  assert(check_with(&a, 8, 0, BLANK) && a.fits && a.visible == 2);
  assert(a.used[GOLD_ENTRY] == 2 && art_colors(&a) == 1);
}

/**
 * @brief A wrong color, an empty frame and a wrong size are found
 *
 * @param none
 * @return none
 */
static void test_bad(void) {
  art_t a;
  assert(!check_with(&a, 8, 0, (Color){254, 170, 0, 255}) && a.foreign == 1);
  assert(!check_with(&a, 8, 5, BLANK) && a.empty == 1 && a.foreign == 0);
  assert(!check_with(&a, 7, 0, BLANK) && !a.fits && a.visible == 0);
}

/**
 * @brief The palette file for Aseprite has the same colors as palette.c
 *
 * @param none
 * @return none
 */
static void test_palette_file(void) {
  assert(palette_save_gpl(&palette, "build/kengine.gpl"));
  char *a = LoadFileText("assets/kengine.gpl");
  char *b = LoadFileText("build/kengine.gpl");
  assert(a && b && strcmp(a, b) == 0);
  UnloadFileText(a), UnloadFileText(b);
}

int main(void) {
  SetTraceLogLevel(LOG_NONE);
  palette_init(&palette), assert(ase_load(&sheet, SHEET));
  test_good(), test_bad(), test_palette_file();
  assert(art_file("assets/coin") && !art_file("assets/nothing"));
  printf("artcheck: good, bad, palette file, files: ok\n");
  return 0;
}
