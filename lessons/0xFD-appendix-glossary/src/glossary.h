/**
 * @file glossary.h
 * @brief Header for the list of words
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

#ifndef GLOSSARY_H
#define GLOSSARY_H

#include "page.h"
#include <stdbool.h>

// Most words in the glossary.
#define GLOSSARY_MAX 2400
// Longest word, meaning and link in bytes.
#define WORD_LEN 80
#define MEANING_LEN 400
#define LINK_LEN 120

/**
 * @brief One word with its meaning
 */
typedef struct {
  char word[WORD_LEN];       // The word as written in the table.
  char meaning[MEANING_LEN]; // What it means.
  char link[LINK_LEN];       // Markdown link to the lesson.
} term_t;

/**
 * @brief Every word of the book
 */
typedef struct {
  term_t rows[GLOSSARY_MAX]; // The words.
  int count;                 // How many there are.
} glossary_t;

/**
 * @brief Cut a line of a Markdown table into its cells
 *
 * A bar behind a backslash belongs to the text of a cell.
 *
 * @param line line, changed
 * @param cells receives the cells without spaces at their ends
 * @param max most cells to return
 * @return number of cells, 0 when the line is not part of a table
 */
int table_cells(char *line, char *cells[], int max);

/**
 * @brief Make the form of a word that is compared: small letters, no marks
 *
 * @param key receives the form
 * @param word word
 * @return key
 */
char *word_key(char key[WORD_LEN], const char *word);

/**
 * @brief Find a word, however it is written
 *
 * @param g glossary
 * @param word word
 * @return index, or -1
 */
int glossary_find(const glossary_t *g, const char *word);

/**
 * @brief Add a word when it is not there yet
 *
 * @param g glossary
 * @param word word
 * @param meaning meaning
 * @param link Markdown link to a lesson
 * @return true when it was added
 */
bool glossary_add(glossary_t *g, const char *word, const char *meaning,
                  const char *link);

/**
 * @brief Take over the edited meanings of an older glossary
 *
 * Words that only the older one has are gone: no lesson defines them now.
 *
 * @param g glossary made from the lessons
 * @param old glossary with edited meanings
 * @return number of words that both have
 */
int glossary_keep(glossary_t *g, const glossary_t *old);

/**
 * @brief Read every table row of a glossary file
 *
 * @param g glossary, all zeros at the start
 * @param text content of the file, changed
 * @return number of words
 */
int glossary_parse(glossary_t *g, char *text);

/**
 * @brief Sort the words and write one table per letter
 *
 * @param g glossary, sorted by this call
 * @param p page
 * @return none
 */
void glossary_write(glossary_t *g, page_t *p);

#endif // GLOSSARY_H
