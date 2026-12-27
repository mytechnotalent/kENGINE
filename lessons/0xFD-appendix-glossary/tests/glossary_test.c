/**
 * @file glossary_test.c
 * @brief Tests reading, finding, adding and sorting of words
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

#include "chapter.h"
#include "glossary.h"
#include "lookup.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

// A small chapter with one word twice and two tables that do not count.
#define CHAPTER                                                                \
  "## Goal\n| x | no |\n## New words\n| Word | Meaning |\n"                    \
  "| --- | --- |\n| Tile | a square |\n| `arena` | memory |\n"                 \
  "| *ARENA* | again |\n### Next\n| y | no |\n"

// Too large for the stack.
static glossary_t g;
static page_t page;

/**
 * @brief Cells are cut at bars, but not at a bar behind a backslash
 *
 * @param none
 * @return none
 */
static void test_cells(void) {
  char line[] = "|  a \\| b |c d |", none[] = "text | more |";
  char *c[4];
  assert(table_cells(line, c, 4) == 2);
  assert(strcmp(c[0], "a \\| b") == 0 && strcmp(c[1], "c d") == 0);
  assert(table_cells(none, c, 4) == 0);
}

/**
 * @brief Only the rows under New words count, and a known word stays
 *
 * @param none
 * @return none
 */
static void test_chapter(void) {
  static char t[] = CHAPTER;
  assert(chapter_words(&g, t, "[0x01](../a/README.md)") == 3);
  assert(g.count == 2 && glossary_find(&g, "tile") == 0);
  assert(strcmp(g.rows[1].meaning, "Memory") == 0);
}

/**
 * @brief Edited meanings stay, links come from the lessons, old words go
 *
 * @param none
 * @return none
 */
static void test_keep(void) {
  static glossary_t old;
  glossary_add(&old, "Arena", "edited", "[0x09](../z/README.md)");
  glossary_add(&old, "gone", "x", "[0x09](../z/README.md)");
  assert(glossary_keep(&g, &old) == 1 && g.count == 2);
  assert(strcmp(g.rows[1].meaning, "edited") == 0);
  assert(strncmp(g.rows[1].link, "[0x01]", 6) == 0);
}

/**
 * @brief Words are sorted without looking at capitals, signs come first
 *
 * @param none
 * @return none
 */
static void test_write(void) {
  assert(glossary_add(&g, "2D", "flat", "[0x02](../b/README.md)"));
  glossary_write(&g, &page);
  const char *a = strstr(page.text, "## Numbers and signs\n\n| Word");
  const char *b = strstr(page.text, "\n## A\n"),
             *c = strstr(page.text, "| Tile");
  assert(a == page.text && b > a && c > b);
}

/**
 * @brief What was written reads back the same
 *
 * @param none
 * @return none
 */
static void test_round_trip(void) {
  static glossary_t back;
  static page_t copy, again;
  copy = page;
  assert(glossary_parse(&back, copy.text) == 3);
  glossary_write(&back, &again);
  assert(strcmp(page.text, again.text) == 0);
}

/**
 * @brief An exact word gives one answer, a part gives every match
 *
 * @param none
 * @return none
 */
static void test_lookup(void) {
  assert(lookup(&g, "TILE") == 1 && lookup(&g, "ar") == 1);
  assert(glossary_add(&g, "tile layer", "a grid", "[0x03](../c/README.md)"));
  assert(lookup(&g, "tile") == 1 && lookup(&g, "til") == 2);
  assert(lookup(&g, "zebra") == 0 && lookup(&g, "") == 0);
}

int main(void) {
  char *words[] = {"ring", "buffer"};
  test_cells(), test_chapter(), test_keep(), test_write(), test_round_trip();
  test_lookup();
  assert(lookup_run("glossary.md", 2, words) == 0);
  printf("glossary: cells, chapter, keep, write, round trip, lookup: ok\n");
  return 0;
}
