/**
 * @file remap.c
 * @brief Index remap tables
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

#include "remap.h"

void remap_identity(remap_t *r, int n) {
  r->count = n < REMAP_MAX ? n : REMAP_MAX;
  for (int i = 0; i < r->count; ++i)
    r->map[i] = (unsigned char)i;
}

int remap_get(const remap_t *r, int index) {
  if (index < 0 || index >= r->count)
    return index;
  return (int)r->map[index];
}

bool remap_set(remap_t *r, int from, int to) {
  if (from < 0 || to < 0 || from >= r->count || to >= r->count)
    return false;
  r->map[from] = (unsigned char)to;
  return true;
}

void remap_swap(remap_t *r, int a, int b) {
  if (a < 0 || b < 0 || a >= r->count || b >= r->count)
    return;
  unsigned char t = r->map[a];
  r->map[a] = r->map[b], r->map[b] = t;
}

void remap_rotate(remap_t *r, int start, int len) {
  if (start < 0 || len <= 1 || start + len > r->count)
    return;
  unsigned char first = r->map[start];
  for (int i = 0; i < len - 1; ++i)
    r->map[start + i] = r->map[start + i + 1];
  r->map[start + len - 1] = first;
}
