/**
 * @file lookup.c
 * @brief Looks up a word in the glossary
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

#include "lookup.h"
#include "raylib.h"
#include <stdio.h>
#include <string.h>

/**
 * @brief Print one word
 *
 * @param t word
 * @return none
 */
static void show(const term_t *t) {
  printf("%s (%.4s)\n  %s\n", t->word, t->link + 1, t->meaning);
}

/**
 * @brief Print every word that contains a text
 *
 * @param g glossary
 * @param part text to look for
 * @return number of words printed
 */
static int show_parts(const glossary_t *g, const char *part) {
  char a[WORD_LEN], b[WORD_LEN];
  int n = 0;
  for (const term_t *t = g->rows; t < g->rows + g->count; ++t)
    if (strstr(word_key(b, t->word), word_key(a, part)) != NULL)
      show(t), ++n;
  return n;
}

int lookup(const glossary_t *g, const char *word) {
  int i = glossary_find(g, word);
  if (i < 0)
    return word[0] != '\0' ? show_parts(g, word) : 0;
  show(&g->rows[i]);
  return 1;
}

/**
 * @brief Join the words of a command line with spaces
 *
 * @param out receives the text
 * @param argc number of words
 * @param argv words
 * @return out
 */
static char *join(char out[WORD_LEN], int argc, char **argv) {
  int n = 0;
  out[0] = '\0';
  for (int i = 0; i < argc && n < WORD_LEN; ++i)
    n += snprintf(out + n, (size_t)(WORD_LEN - n), "%s%s", i ? " " : "",
                  argv[i]);
  return out;
}

/**
 * @brief Read a glossary file
 *
 * @param g glossary, all zeros at the start
 * @param path file
 * @return number of words, 0 when the file is missing
 */
static int load(glossary_t *g, const char *path) {
  char *text = LoadFileText(path);
  int count = text != NULL ? glossary_parse(g, text) : 0;
  return UnloadFileText(text), count;
}

int lookup_run(const char *path, int argc, char **argv) {
  static glossary_t g;
  char word[WORD_LEN];
  int count = load(&g, path);
  if (lookup(&g, join(word, argc, argv)) > 0)
    return 0;
  return printf("nothing for \"%s\" in %d words\n", word, count), 1;
}
