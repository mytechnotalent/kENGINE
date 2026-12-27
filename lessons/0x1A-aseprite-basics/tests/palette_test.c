/**
 * @file palette_test.c
 * @brief Tests for palette parsing and lookup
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

#include "palette.h"
#include "textfile.h"
#include <assert.h>
#include <string.h>

/**
 * @brief Two colors parse out of a small GPL text
 *
 * @param none
 * @return none
 */
static void test_parse(void) {
  palette_t p;
  const char *text = "GIMP Palette\nName: x\n#\n 1 2 3 a\n 4 5 6 b\n";
  assert(palette_parse(&p, text));
  assert(p.count == 2);
  assert(p.colors[0].r == 1 && p.colors[1].b == 6);
}

/**
 * @brief Broken lines and out-of-range channels are ignored
 *
 * @param none
 * @return none
 */
static void test_bad_lines(void) {
  palette_t p;
  const char *text = "GIMP Palette\nColumns: 8\n 1 2\n300 0 0 x\n 7 8 9 ok\n";
  assert(palette_parse(&p, text));
  assert(p.count == 1);
  assert(p.colors[0].r == 7);
}

/**
 * @brief The palette stops at its maximum size
 *
 * @param none
 * @return none
 */
static void test_overflow(void) {
  char text[2048] = "GIMP Palette\n";
  palette_t p;
  for (int i = 0; i < 100; ++i)
    strcat(text, "1 2 3 x\n");
  assert(palette_parse(&p, text));
  assert(p.count == PALETTE_MAX);
}

/**
 * @brief A failed parse leaves the old palette intact
 *
 * @param none
 * @return none
 */
static void test_keep(void) {
  palette_t p;
  palette_parse(&p, "1 2 3 a\n");
  assert(!palette_parse(&p, ""));
  assert(p.count == 1);
}

/**
 * @brief Access is bounds-checked and search is exact
 *
 * @param none
 * @return none
 */
static void test_query(void) {
  palette_t p;
  palette_parse(&p, "10 20 30 a\n40 50 60 b\n");
  assert(palette_at(&p, 1).g == 50);
  assert(palette_at(&p, 9).a == 0);
  assert(palette_find(&p, (Color){40, 50, 60, 255}) == 1);
  assert(palette_find(&p, (Color){0, 0, 0, 255}) == -1);
}

/**
 * @brief A file loads through the text reader
 *
 * @param none
 * @return none
 */
static void test_load(void) {
  palette_t p;
  assert(file_write("build/p.gpl", "GIMP Palette\n9 8 7 x\n"));
  assert(palette_load(&p, "build/p.gpl"));
  assert(p.count == 1 && p.colors[0].g == 8);
}

/**
 * @brief Fill a buffer with a comment line and end it with one color
 *
 * @param text buffer
 * @param n length of the finished text
 * @return none
 */
static void long_text(char *text, int n) {
  memset(text, '#', (size_t)n);
  strcpy(text + n - 10, "\n5 6 7 xx\n");
}

/**
 * @brief Every text up to the limit is read to its end
 *
 * @param none
 * @return none
 */
static void test_long(void) {
  char text[PALETTE_TEXT + 1];
  palette_t p = {0};
  long_text(text, PALETTE_TEXT - 1);
  assert(palette_parse(&p, text));
  assert(p.count == 1 && p.colors[0].b == 7);
}

/**
 * @brief A text or file above the limit is refused, not cut
 *
 * @param none
 * @return none
 */
static void test_too_long(void) {
  char text[PALETTE_TEXT + 1];
  palette_t p = {0};
  long_text(text, PALETTE_TEXT);
  assert(!palette_parse(&p, text) && p.count == 0);
  assert(file_write("build/big.gpl", text));
  assert(!palette_load(&p, "build/big.gpl"));
}

/**
 * @brief Any index wraps into the palette
 *
 * @param none
 * @return none
 */
static void test_wrap(void) {
  palette_t p = {.count = 3};
  assert(palette_wrap(&p, 3) == 0 && palette_wrap(&p, -1) == 2);
  assert(palette_wrap(&p, -8) == 1 && palette_wrap(&p, 11) == 2);
  p.count = 0;
  assert(palette_wrap(&p, 5) == 0);
}

int main(void) {
  test_parse(), test_bad_lines();
  test_overflow(), test_keep(), test_query(), test_load();
  test_long(), test_too_long(), test_wrap();
  return 0;
}
