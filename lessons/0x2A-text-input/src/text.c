/**
 * @file text.c
 * @brief The editable text buffer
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

#include "text.h"
#include <stdio.h>
#include <string.h>

void text_init(text_t *t) {
  t->chars[0] = '\0';
  t->len = 0;
  t->cursor = 0;
}

bool text_insert(text_t *t, char c) {
  if (t->len >= TEXT_MAX)
    return false;
  memmove(t->chars + t->cursor + 1, t->chars + t->cursor,
          (size_t)(t->len - t->cursor + 1));
  t->chars[t->cursor++] = c, ++t->len;
  return true;
}

bool text_backspace(text_t *t) {
  if (t->cursor == 0)
    return false;
  memmove(t->chars + t->cursor - 1, t->chars + t->cursor,
          (size_t)(t->len - t->cursor + 1));
  --t->cursor, --t->len;
  return true;
}

bool text_delete(text_t *t) {
  if (t->cursor >= t->len)
    return false;
  memmove(t->chars + t->cursor, t->chars + t->cursor + 1,
          (size_t)(t->len - t->cursor));
  --t->len;
  return true;
}

void text_left(text_t *t) {
  if (t->cursor > 0)
    --t->cursor;
}

void text_right(text_t *t) {
  if (t->cursor < t->len)
    ++t->cursor;
}

void text_home(text_t *t) { t->cursor = 0; }

void text_end(text_t *t) { t->cursor = t->len; }

void text_set(text_t *t, const char *s) {
  snprintf(t->chars, TEXT_MAX + 1, "%s", s);
  t->len = (int)strlen(t->chars);
  t->cursor = t->len;
}
