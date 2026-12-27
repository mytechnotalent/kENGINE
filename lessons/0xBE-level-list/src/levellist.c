/**
 * @file levellist.c
 * @brief Level list navigation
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
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER
 * DEALINGS IN THE SOFTWARE.
 */

#include "levellist.h"
#include <stddef.h>

void levellist_init(levellist_t *l, const campaign_t *c) {
  l->camp = c;
  l->selected = 0;
}

void levellist_next(levellist_t *l) {
  if (l->camp == NULL || l->camp->count <= 0)
    return;
  l->selected = (l->selected + 1) % l->camp->count;
}

void levellist_prev(levellist_t *l) {
  if (l->camp == NULL || l->camp->count <= 0)
    return;
  l->selected--;
  if (l->selected < 0)
    l->selected = l->camp->count - 1;
}

const char *levellist_selected(const levellist_t *l) {
  if (l->camp == NULL)
    return NULL;
  return campaign_get(l->camp, l->selected);
}

int levellist_index(const levellist_t *l) { return l->selected; }
