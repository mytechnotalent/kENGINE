/**
 * @file rlist.c
 * @brief The sorted sprite list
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

#include "rlist.h"
#include <stddef.h>

void rlist_init(rlist_t *l) { l->count = 0; }

bool rlist_push(rlist_t *l, sprite_t s) {
  if (l->count >= RLIST_MAX)
    return false;
  l->items[l->count++] = s;
  return true;
}

/**
 * @brief Move one sprite into its sorted place
 *
 * @param l list
 * @param i index of the sprite to insert
 * @return none
 */
static void insert(rlist_t *l, int i) {
  sprite_t key = l->items[i];
  int j = i - 1;
  while (j >= 0 && l->items[j].layer > key.layer)
    l->items[j + 1] = l->items[j], --j;
  l->items[j + 1] = key;
}

void rlist_sort(rlist_t *l) {
  for (int i = 1; i < l->count; ++i)
    insert(l, i);
}

const sprite_t *rlist_at(const rlist_t *l, int i) {
  if (i < 0 || i >= l->count)
    return NULL;
  return &l->items[i];
}

int rlist_count(const rlist_t *l) { return l->count; }
