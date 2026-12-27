/**
 * @file level_def.c
 * @brief Turn content rows into level definitions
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
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER
 * DEALINGS IN THE SOFTWARE.
 */

#include "level_def.h"
#include "validate.h"
#include <stdio.h>

bool level_from_entry(const content_entry_t *e, level_def_t *out) {
  if (e == NULL || out == NULL || e->kind != CONTENT_LEVEL || e->value <= 0)
    return false;
  snprintf(out->name, CONTENT_TEXT, "%s", e->name);
  out->rooms = e->value;
  return true;
}

int level_defs_from(const content_table_t *t, level_def_t *out, int max) {
  int n = 0;
  int rows = content_validate(t).ok ? t->count : 0;
  for (int i = 0; i < rows && n < max; ++i)
    if (level_from_entry(content_get(t, i), &out[n]))
      n++;
  return n;
}
