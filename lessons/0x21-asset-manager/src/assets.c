/**
 * @file assets.c
 * @brief The reference-counted asset cache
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

#include "assets.h"
#include <string.h>

void assets_init(assets_t *a, asset_load_fn load, asset_free_fn unload) {
  a->count = 0;
  a->load = load;
  a->unload = unload;
}

/**
 * @brief Index of a cached asset
 *
 * @param a cache
 * @param name asset name
 * @return index, or -1
 */
static int assets_find(const assets_t *a, const char *name) {
  for (int i = 0; i < a->count; ++i)
    if (strcmp(a->items[i].name, name) == 0)
      return i;
  return -1;
}

/**
 * @brief Load a new asset into the next slot
 *
 * @param a cache
 * @param name asset name
 * @return data, or NULL
 */
static void *acquire_new(assets_t *a, const char *name) {
  asset_t *s = &a->items[a->count];
  if (a->count >= ASSETS_MAX || (s->data = a->load(name)) == NULL)
    return NULL;
  s->name = name, s->refs = 1;
  ++a->count;
  return s->data;
}

void *assets_acquire(assets_t *a, const char *name) {
  int i = assets_find(a, name);
  if (i >= 0)
    return ++a->items[i].refs, a->items[i].data;
  return acquire_new(a, name);
}

bool assets_release(assets_t *a, const char *name) {
  int i = assets_find(a, name);
  if (i < 0 || --a->items[i].refs > 0)
    return i >= 0;
  a->unload(a->items[i].data);
  a->items[i] = a->items[--a->count];
  return true;
}

int assets_refs(const assets_t *a, const char *name) {
  int i = assets_find(a, name);
  return i >= 0 ? a->items[i].refs : 0;
}

int assets_count(const assets_t *a) { return a->count; }
