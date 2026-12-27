/**
 * @file chapter.c
 * @brief Reads the new words of a lesson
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
#include "repo.h"
#include <ctype.h>
#include <string.h>

/**
 * @brief Whether a table row defines a word
 *
 * @param word first cell of the row
 * @return false for the head of the table and the line below it
 */
static bool defines(const char *word) {
  return strcmp(word, "Word") != 0 && strncmp(word, "---", 3) != 0;
}

/**
 * @brief Add the word of one table row
 *
 * @param g glossary
 * @param line line of the chapter, changed
 * @param link link to the lesson
 * @return 1 when the line defines a word, otherwise 0
 */
static int read_row(glossary_t *g, char *line, const char *link) {
  char *c[2];
  if (table_cells(line, c, 2) < 2 || !defines(c[0]))
    return 0;
  c[1][0] = (char)toupper((unsigned char)c[1][0]);
  glossary_add(g, c[0], c[1], link);
  return 1;
}

/**
 * @brief Whether a line belongs to the section New words
 *
 * @param line line of the chapter
 * @param inside answer for the line before
 * @return the same answer, until a heading changes it
 */
static bool in_section(const char *line, bool inside) {
  return line[0] == '#' ? strcmp(line, "## New words") == 0 : inside;
}

int chapter_words(glossary_t *g, char *text, const char *link) {
  int n = 0;
  bool inside = false;
  for (char *l = text_next_line(&text); l; l = text_next_line(&text))
    if ((inside = in_section(l, inside)))
      n += read_row(g, l, link);
  return n;
}
