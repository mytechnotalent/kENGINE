/**
 * @file tally.c
 * @brief Counts in how many lessons a name appears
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

#include "tally.h"
#include <stddef.h>
#include <stdio.h>
#include <string.h>

const tally_row_t *tally_find(const tally_t *t, const char *name) {
  for (int i = 0; i < t->count; ++i)
    if (strcmp(t->rows[i].name, name) == 0)
      return &t->rows[i];
  return NULL;
}

/**
 * @brief Add a name that was never seen before
 *
 * @param t tally
 * @param name name
 * @param lesson lesson number
 * @return none
 */
static void add_row(tally_t *t, const char *name, int lesson) {
  if (t->count >= TALLY_MAX)
    return;
  tally_row_t *r = &t->rows[t->count++];
  *r = (tally_row_t){.lessons = 1, .first = lesson, .last = lesson};
  snprintf(r->name, sizeof(r->name), "%s", name);
}

void tally_add(tally_t *t, const char *name, int lesson) {
  const tally_row_t *found = tally_find(t, name);
  if (found == NULL)
    add_row(t, name, lesson), found = &t->rows[t->count - 1];
  tally_row_t *r = &t->rows[found - t->rows];
  r->lessons += r->last != lesson, r->last = lesson;
}
