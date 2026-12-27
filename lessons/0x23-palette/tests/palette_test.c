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
#include <stdio.h>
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
 * @brief Nearest finds exact and close colors, and handles an empty palette
 *
 * @param none
 * @return none
 */
static void test_nearest(void) {
  palette_t p, e = {0};
  palette_parse(&p, "0 0 0 a\n255 255 255 b\n");
  assert(palette_nearest(&p, (Color){0, 0, 0, 255}) == 0);
  assert(palette_nearest(&p, (Color){250, 245, 240, 255}) == 1);
  assert(palette_nearest(&e, (Color){1, 2, 3, 255}) == -1);
}

/**
 * @brief Swap exchanges entries and ignores bad indices
 *
 * @param none
 * @return none
 */
static void test_swap(void) {
  palette_t p;
  palette_parse(&p, "1 2 3 a\n4 5 6 b\n");
  palette_swap(&p, 0, 1);
  assert(p.colors[0].r == 4 && p.colors[1].r == 1);
  palette_swap(&p, 0, 9);
  assert(p.colors[0].r == 4);
}

/**
 * @brief Copy duplicates the whole palette
 *
 * @param none
 * @return none
 */
static void test_copy(void) {
  palette_t a, b;
  palette_parse(&a, "1 2 3 a\n");
  palette_copy(&b, &a);
  assert(b.count == 1 && b.colors[0].g == 2);
}

/**
 * @brief Blend hits both ends and the middle
 *
 * @param none
 * @return none
 */
static void test_blend(void) {
  Color a = {0, 0, 0, 255}, b = {200, 100, 50, 255};
  assert(palette_blend(a, b, 0.0f).r == 0);
  assert(palette_blend(a, b, 1.0f).r == 200);
  assert(palette_blend(a, b, 0.5f).g == 50);
}

/**
 * @brief A full tint replaces every channel
 *
 * @param none
 * @return none
 */
static void test_tint(void) {
  palette_t p;
  palette_parse(&p, "0 0 0 a\n");
  palette_tint(&p, (Color){255, 255, 255, 255}, 1.0f);
  assert(p.colors[0].r == 255);
}

/**
 * @brief Write a palette file with long color names
 *
 * @param path file to create
 * @param n number of colors
 * @return none
 */
static void write_long(const char *path, int n) {
  static char text[20000];
  int at = snprintf(text, sizeof(text), "GIMP Palette\nColumns: 8\n#\n");
  for (int i = 0; i < n; ++i)
    at += snprintf(text + at, sizeof(text) - (size_t)at,
                   "%3d %3d 100\tDungeon stone shade number %02d\n", i, i, i);
  assert(file_write(path, text));
}

/**
 * @brief A full palette with long names keeps all 64 colors
 *
 * @param none
 * @return none
 */
static void test_full_file(void) {
  palette_t p;
  write_long("build/full.gpl", PALETTE_MAX);
  assert(palette_load(&p, "build/full.gpl"));
  assert(p.count == PALETTE_MAX);
  assert(p.colors[63].r == 63 && p.colors[63].b == 100);
}

/**
 * @brief A file too long to read whole is refused, not cut
 *
 * @param none
 * @return none
 */
static void test_too_long(void) {
  palette_t p = {.count = 3};
  write_long("build/long.gpl", 250);
  assert(!palette_load(&p, "build/long.gpl"));
  assert(p.count == 3);
}

int main(void) {
  test_parse(), test_bad_lines();
  test_overflow(), test_keep(), test_query(), test_load();
  test_nearest(), test_swap(), test_copy(), test_blend(), test_tint();
  test_full_file(), test_too_long();
  return 0;
}
