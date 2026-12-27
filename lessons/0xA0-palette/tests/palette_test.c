/**
 * @file palette_test.c
 * @brief Tests for the shared palette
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

#include "palette.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

// Longest palette file compared.
#define FILE_MAX 4096

/**
 * @brief Whether an entry has these values
 *
 * @param i entry number
 * @param c expected color
 * @return true when equal
 */
static bool entry_is(int i, Color c) {
  palette_t p;
  palette_init(&p);
  return ColorIsEqual(palette_color(&p, i), c);
}

/**
 * @brief There are 64 entries: transparent, black and the cube
 *
 * @param none
 * @return none
 */
static void test_entries(void) {
  palette_t p;
  palette_init(&p);
  assert(palette_count(&p) == 64);
  assert(entry_is(0, BLANK) && entry_is(1, BLACK));
  assert(entry_is(27, (Color){85, 170, 255, 255}));
  assert(entry_is(63, WHITE));
}

/**
 * @brief Numbers outside the palette give BLANK
 *
 * @param none
 * @return none
 */
static void test_blank(void) {
  assert(entry_is(-1, BLANK) && entry_is(64, BLANK));
}

/**
 * @brief Every entry finds itself, so no color is there twice
 *
 * @param none
 * @return none
 */
static void test_find(void) {
  palette_t p;
  palette_init(&p);
  for (int i = 0; i < palette_count(&p); ++i)
    assert(palette_find(&p, palette_color(&p, i)) == i);
  assert(palette_find(&p, (Color){1, 2, 3, 255}) == -1);
}

/**
 * @brief Opaque colors never become transparent
 *
 * @param none
 * @return none
 */
static void test_nearest(void) {
  palette_t p;
  palette_init(&p);
  assert(palette_nearest(&p, (Color){10, 10, 10, 255}) == 1);
  assert(palette_nearest(&p, (Color){250, 5, 5, 255}) == 48);
  assert(palette_nearest(&p, (Color){100, 100, 100, 255}) == 21);
  assert(palette_nearest(&p, (Color){250, 5, 5, 0}) == 0);
}

/**
 * @brief An empty palette has no nearest color
 *
 * @param none
 * @return none
 */
static void test_empty(void) {
  palette_t p = {0};
  assert(palette_nearest(&p, BLACK) == -1);
}

/**
 * @brief Read a file as text
 *
 * @param path file path
 * @param buf destination of FILE_MAX bytes
 * @return none
 */
static void slurp(const char *path, char *buf) {
  FILE *f = fopen(path, "rb");
  assert(f != NULL);
  buf[fread(buf, 1, FILE_MAX - 1, f)] = '\0';
  fclose(f);
}

/**
 * @brief The committed palette file is exactly what the code exports
 *
 * @param none
 * @return none
 */
static void test_gpl(void) {
  char ours[FILE_MAX], committed[FILE_MAX];
  palette_t p;
  palette_init(&p);
  assert(palette_save_gpl(&p, "build/kengine.gpl"));
  slurp("build/kengine.gpl", ours), slurp("assets/kengine.gpl", committed);
  assert(strcmp(ours, committed) == 0);
}

int main(void) {
  test_entries(), test_blank(), test_find(), test_nearest();
  test_empty(), test_gpl();
  return 0;
}
