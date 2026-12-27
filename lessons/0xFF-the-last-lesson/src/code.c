/**
 * @file code.c
 * @brief Finds names in C source and in chapters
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

#include "code.h"
#include <ctype.h>
#include <stdio.h>
#include <string.h>

/**
 * @brief End of a line, going on after a backslash
 *
 * @param p start
 * @return the line end, or the end of the text
 */
static char *line_end(char *p) {
  p += strcspn(p, "\n");
  while (p[0] == '\n' && p[-1] == '\\')
    p += 1 + strcspn(p + 1, "\n");
  return p;
}

/**
 * @brief End of a string or a character
 *
 * @param p opening quote
 * @return place after the closing quote, or the end of the line
 */
static char *quote_end(char *p) {
  char quote = *p++;
  while (*p != '\0' && *p != '\n' && *p != quote)
    p += p[0] == '\\' && p[1] != '\0' ? 2 : 1;
  return *p == quote ? p + 1 : p;
}

/**
 * @brief End of a comment with a star
 *
 * @param p opening slash
 * @return place after the comment, or the end of the text
 */
static char *star_end(char *p) {
  char *end = strstr(p + 2, "*/");
  return end ? end + 2 : p + strlen(p);
}

/**
 * @brief End of whatever is not code at a place
 *
 * @param p place
 * @return p itself when code stands there
 */
static char *skip_end(char *p) {
  if (*p == '#' || strncmp(p, "//", 2) == 0)
    return line_end(p);
  if (strncmp(p, "/*", 2) == 0)
    return star_end(p);
  return *p == '"' || *p == '\'' ? quote_end(p) : p;
}

/**
 * @brief Overwrite a stretch of text with spaces, but no line ends
 *
 * @param p start
 * @param end end, not included
 * @return end
 */
static char *wipe(char *p, char *end) {
  for (; p < end; ++p)
    *p = *p == '\n' ? '\n' : ' ';
  return end;
}

void code_blank(char *text) {
  while (*text != '\0') {
    char *end = skip_end(text);
    text = end > text ? wipe(text, end) : text + 1;
  }
}

void prose_blank(char *text) {
  bool fenced = false;
  for (char *end = text; *text != '\0'; text = end + (*end == '\n')) {
    bool fence = strncmp(text, "```", 3) == 0;
    end = text + strcspn(text, "\n"), fenced = fenced != fence;
    wipe(text, fenced || fence ? end : text);
  }
}

/**
 * @brief Whether a character may stand in a name
 *
 * @param c character
 * @return true for letters, digits and the underscore
 */
static bool in_name(char c) { return isalnum((unsigned char)c) || c == '_'; }

/**
 * @brief Length of the name or number at a place
 *
 * @param p place
 * @return length in bytes
 */
static size_t name_length(const char *p) {
  size_t n = 0;
  while (in_name(p[n]))
    ++n;
  return n;
}

bool next_word(const char **at, char word[WORD_LEN], bool *call) {
  const char *p = *at;
  while (*p != '\0' && (!in_name(*p) || isdigit((unsigned char)*p)))
    p += in_name(*p) ? name_length(p) : 1;
  int n = (int)name_length(p);
  snprintf(word, WORD_LEN, "%.*s", n, p), *at = p + n;
  return *call = p[n + (int)strspn(p + n, " \n")] == '(', n > 0;
}
