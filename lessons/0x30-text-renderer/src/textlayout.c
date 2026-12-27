/**
 * @file textlayout.c
 * @brief Word wrapping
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

#include "textlayout.h"

/**
 * @brief Everything one wrap needs
 */
typedef struct {
  const char *text;   // Source text.
  int width;          // Maximum width.
  measure_fn measure; // Measuring function.
  void *user;         // Passed to measure.
} wrap_t;

/**
 * @brief End of the longest prefix that fits
 *
 * @param w wrap state
 * @param start line start
 * @return exclusive end offset
 */
static int line_end(wrap_t *w, int start) {
  int end = start;
  while (w->text[end] && w->text[end] != '\n' &&
         (end == start ||
          w->measure(w->text + start, end + 1 - start, w->user) <= w->width))
    ++end;
  return end;
}

/**
 * @brief Back up to the last space, if there is one
 *
 * @param text source
 * @param start line start
 * @param end current end
 * @return adjusted end
 */
static int word_end(const char *text, int start, int end) {
  if (text[end] == '\0' || text[end] == '\n' || text[end] == ' ')
    return end;
  for (int i = end - 1; i > start; --i)
    if (text[i] == ' ')
      return i;
  return end;
}

/**
 * @brief Wrap one line and return where the next starts
 *
 * @param out layout
 * @param w wrap state
 * @param start line start
 * @return next line start
 */
static int wrap_line(layout_t *out, wrap_t *w, int start) {
  int end = word_end(w->text, start, line_end(w, start));
  line_t *l = &out->lines[out->count++];
  l->start = start, l->len = end - start;
  while (w->text[end] == ' ')
    ++end;
  return w->text[end] == '\n' ? end + 1 : end;
}

void layout_wrap(layout_t *out, const char *text, int width, measure_fn measure,
                 void *user) {
  wrap_t w = {text, width, measure, user};
  out->count = 0;
  int start = 0;
  while (text[start] && out->count < LAYOUT_MAX)
    start = wrap_line(out, &w, start);
}
