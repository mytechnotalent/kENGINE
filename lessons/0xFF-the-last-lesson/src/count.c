/**
 * @file count.c
 * @brief Counts lines, functions and tests in C files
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

#include "count.h"
#include "code.h"
#include <string.h>

/**
 * @brief Count the lines of a text
 *
 * @param text text
 * @param code true to count only lines that are not empty
 * @return number of lines
 */
static int count_lines(const char *text, bool code) {
  int n = 0;
  for (size_t size; *text != '\0'; text += size + (text[size] == '\n')) {
    size = strcspn(text, "\n");
    n += !code || strspn(text, " \t") < size;
  }
  return n;
}

/**
 * @brief Whether a sign is a space or a line end
 *
 * @param c sign
 * @return true for signs without ink
 */
static bool is_blank(char c) { return c == ' ' || c == '\n' || c == '\t'; }

/**
 * @brief Count the functions with a body
 *
 * A brace outside every other brace starts a function when the last sign
 * before it is a closing parenthesis.
 *
 * @param text blanked source
 * @return number of functions
 */
static int count_functions(const char *text) {
  int n = 0, depth = 0;
  char last = ' ';
  for (; *text != '\0'; last = is_blank(*text) ? last : *text, ++text)
    n += *text == '{' && depth == 0 && last == ')',
        depth += (*text == '{') - (*text == '}');
  return n;
}

/**
 * @brief Count the calls of assert
 *
 * @param text blanked source
 * @return number of calls
 */
static int count_checks(const char *text) {
  char word[WORD_LEN];
  bool call;
  int n = 0;
  while (next_word(&text, word, &call))
    n += call && strcmp(word, "assert") == 0;
  return n;
}

count_t count_file(const char *path, char *text) {
  count_t c = {{1, count_lines(text, false), 0, 0, 0, 0}};
  code_blank(text);
  c.n[N_CODE] = count_lines(text, true);
  c.n[N_FUNCTIONS] = count_functions(text);
  c.n[N_TESTS] = strstr(path, "/tests/") != NULL;
  return c.n[N_CHECKS] = count_checks(text), c;
}

void count_add(count_t *sum, const count_t *c) {
  for (int i = 0; i < N_KINDS; ++i)
    sum->n[i] += c->n[i];
}

/**
 * @brief Make a number from a text, with the rule FNV-1a
 *
 * @param text text
 * @return number, different for different texts in all likelihood
 */
static uint64_t mark_of(const char *text) {
  uint64_t h = 14695981039346656037u;
  for (; *text != '\0'; ++text)
    h = (h ^ (unsigned char)*text) * 1099511628211u;
  return h;
}

/**
 * @brief Whether a number is in the list
 *
 * @param s files seen before
 * @param mark number of a file
 * @return true when it is
 */
static bool has_mark(const seen_t *s, uint64_t mark) {
  for (int i = 0; i < s->count; ++i)
    if (s->marks[i] == mark)
      return true;
  return false;
}

bool seen_first(seen_t *s, const char *text) {
  uint64_t mark = mark_of(text);
  if (has_mark(s, mark) || s->count >= SEEN_MAX)
    return false;
  s->marks[s->count++] = mark;
  return true;
}
