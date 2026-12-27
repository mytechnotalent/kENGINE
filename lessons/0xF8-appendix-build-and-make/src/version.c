/**
 * @file version.c
 * @brief Finds and compares version numbers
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

#include "version.h"
#include <stdlib.h>
#include <string.h>

// Characters a version number starts with.
#define DIGITS "0123456789"
// Characters of a version number.
#define VERSION_CHARS "0123456789."

/**
 * @brief Length of the version number a text starts with
 *
 * @param text text that starts with a digit
 * @return length, or 0 when there is no dot inside or no room
 */
static size_t version_length(const char *text) {
  size_t n = strspn(text, VERSION_CHARS), dot = strcspn(text, ".");
  return dot + 1 < n && n < VERSION_TEXT ? n : 0;
}

bool version_find(const char *text, char out[VERSION_TEXT]) {
  const char *p = strpbrk(text, DIGITS);
  while (p != NULL && version_length(p) == 0)
    p = strpbrk(p + strspn(p, VERSION_CHARS), DIGITS);
  size_t n = p ? version_length(p) : 0;
  return memcpy(out, n ? p : "", n), out[n] = '\0', n > 0;
}

/**
 * @brief Go to the next part of a version
 *
 * @param v version
 * @return text after the next dot, or the end
 */
static const char *next_part(const char *v) {
  v += strcspn(v, ".");
  return v[0] == '.' ? v + 1 : v;
}

int version_compare(const char *a, const char *b) {
  int diff = 0;
  for (int i = 0; i < VERSION_PARTS && diff == 0; ++i) {
    diff = atoi(a) - atoi(b);
    a = next_part(a), b = next_part(b);
  }
  return diff;
}
