/**
 * @file glossary.c
 * @brief Reads, searches and writes the list of words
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

#include "glossary.h"
#include "repo.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/**
 * @brief Remove the spaces at both ends of a text
 *
 * @param s text, changed
 * @return its first letter that is not a space
 */
static char *trim(char *s) {
  s += strspn(s, " ");
  size_t n = strlen(s);
  while (n > 0 && s[n - 1] == ' ')
    s[--n] = '\0';
  return s;
}

/**
 * @brief Find the next bar that is not behind a backslash
 *
 * @param s text
 * @return the bar, or NULL
 */
static char *next_bar(char *s) {
  char *bar = strchr(s, '|');
  while (bar != NULL && bar > s && bar[-1] == '\\')
    bar = strchr(bar + 1, '|');
  return bar;
}

/**
 * @brief Cut off one cell at the next bar
 *
 * @param at place in the line, moved behind the bar
 * @return the cell, or NULL when no bar follows
 */
static char *cut_cell(char **at) {
  char *cell = *at, *bar = next_bar(cell);
  if (bar == NULL)
    return NULL;
  *bar = '\0', *at = bar + 1;
  return trim(cell);
}

int table_cells(char *line, char *cells[], int max) {
  int n = 0;
  if (*line++ != '|')
    return 0;
  while (n < max && (cells[n] = cut_cell(&line)) != NULL)
    ++n;
  return n;
}

char *word_key(char key[WORD_LEN], const char *word) {
  int n = 0;
  for (; *word != '\0' && n < WORD_LEN - 1; ++word)
    if (*word != '`' && *word != '*')
      key[n++] = (char)tolower((unsigned char)*word);
  key[n] = '\0';
  return key;
}

int glossary_find(const glossary_t *g, const char *word) {
  char a[WORD_LEN], b[WORD_LEN];
  word_key(a, word);
  for (int i = 0; i < g->count; ++i)
    if (strcmp(a, word_key(b, g->rows[i].word)) == 0)
      return i;
  return -1;
}

/**
 * @brief Fill in a word
 *
 * @param t place
 * @param word word
 * @param meaning meaning
 * @param link link
 * @return none
 */
static void fill(term_t *t, const char *word, const char *meaning,
                 const char *link) {
  snprintf(t->word, WORD_LEN, "%s", word);
  snprintf(t->meaning, MEANING_LEN, "%s", meaning);
  snprintf(t->link, LINK_LEN, "%s", link);
}

bool glossary_add(glossary_t *g, const char *word, const char *meaning,
                  const char *link) {
  if (g->count >= GLOSSARY_MAX || glossary_find(g, word) >= 0)
    return false;
  fill(&g->rows[g->count++], word, meaning, link);
  return true;
}

/**
 * @brief Take over the edited meaning of one word
 *
 * @param t word
 * @param old glossary with edited meanings
 * @return 1 when the older glossary has the word, otherwise 0
 */
static int keep_one(term_t *t, const glossary_t *old) {
  int at = glossary_find(old, t->word);
  if (at < 0)
    return 0;
  strcpy(t->meaning, old->rows[at].meaning);
  return 1;
}

int glossary_keep(glossary_t *g, const glossary_t *old) {
  int kept = 0;
  for (int i = 0; i < g->count; ++i)
    kept += keep_one(&g->rows[i], old);
  return kept;
}

int glossary_parse(glossary_t *g, char *text) {
  char *c[3];
  for (char *l = text_next_line(&text); l != NULL; l = text_next_line(&text))
    if (table_cells(l, c, 3) == 3 && c[2][0] == '[')
      glossary_add(g, c[0], c[1], c[2]);
  return g->count;
}

/**
 * @brief Letter under which a word is listed
 *
 * @param t word
 * @return capital letter, or '#' for words that start with something else
 */
static char letter_of(const term_t *t) {
  char key[WORD_LEN];
  int first = (unsigned char)word_key(key, t->word)[0];
  return isalpha(first) ? (char)toupper(first) : '#';
}

/**
 * @brief Order of two words, for qsort
 *
 * @param a first word
 * @param b second word
 * @return negative, zero or positive
 */
static int by_word(const void *a, const void *b) {
  const term_t *x = a, *y = b;
  char kx[WORD_LEN], ky[WORD_LEN];
  int letters = letter_of(x) - letter_of(y);
  return letters ? letters
                 : strcmp(word_key(kx, x->word), word_key(ky, y->word));
}

/**
 * @brief Write the heading of a letter and the head of its table
 *
 * @param p page
 * @param letter letter, or '#'
 * @return none
 */
static void write_letter(page_t *p, char letter) {
  const char title[] = {letter, '\0'};
  page_add(p, "%s## %s\n\n", p->length > 0 ? "\n" : "",
           letter == '#' ? "Numbers and signs" : title);
  page_add(p, "| Word | Meaning | Lesson |\n| --- | --- | --- |\n");
}

/**
 * @brief Write one word, after the head of its table when a new letter starts
 *
 * @param p page
 * @param t word
 * @param first whether no word stands before it
 * @return none
 */
static void write_term(page_t *p, const term_t *t, bool first) {
  if (first || letter_of(t) != letter_of(t - 1))
    write_letter(p, letter_of(t));
  page_add(p, "| %s | %s | %s |\n", t->word, t->meaning, t->link);
}

void glossary_write(glossary_t *g, page_t *p) {
  qsort(g->rows, (size_t)g->count, sizeof(g->rows[0]), by_word);
  for (int i = 0; i < g->count; ++i)
    write_term(p, &g->rows[i], i == 0);
}
