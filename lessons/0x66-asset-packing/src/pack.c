/**
 * @file pack.c
 * @brief The asset pack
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

#include "pack.h"
#include <stdio.h>
#include <string.h>

void pack_init(pack_t *p) {
  p->count = 0;
  p->used = 0;
}

/**
 * @brief Whether another asset fits
 *
 * @param p pack
 * @param name asset name
 * @param size byte count
 * @return true when it fits
 */
static bool can_add(const pack_t *p, const char *name, int size) {
  return name != NULL && size >= 0 && p->count < PACK_MAX &&
         size <= PACK_BYTES - p->used && strlen(name) < PACK_NAME;
}

/**
 * @brief Reserve and describe a new entry
 *
 * @param p pack
 * @param name asset name
 * @param size byte count
 * @return entry
 */
static pack_entry_t *new_entry(pack_t *p, const char *name, int size) {
  pack_entry_t *e = &p->entries[p->count++];
  snprintf(e->name, PACK_NAME, "%s", name);
  e->offset = p->used, e->size = size;
  return e;
}

int pack_add(pack_t *p, const char *name, const void *bytes, int size) {
  if (!can_add(p, name, size))
    return -1;
  pack_entry_t *e = new_entry(p, name, size);
  memcpy(p->data + p->used, bytes, (size_t)size);
  p->used += size;
  return e->offset;
}

const void *pack_get(const pack_t *p, const char *name, int *size) {
  for (int i = 0; i < p->count; ++i)
    if (strcmp(p->entries[i].name, name) == 0)
      return *size = p->entries[i].size, p->data + p->entries[i].offset;
  return NULL;
}

int pack_used(const pack_t *p) { return p->used; }
