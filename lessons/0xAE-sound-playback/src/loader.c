/**
 * @file loader.c
 * @brief Sound loading state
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

#include "loader.h"

/**
 * @brief Whether an index is valid
 *
 * @param l loader
 * @param index slot index
 * @return true when valid
 */
static bool valid_index(const sfx_loader_t *l, int index) {
  return index >= 0 && index < l->count;
}

void loader_init(sfx_loader_t *l, const sfx_manifest_t *m) {
  l->count = m->count;
  for (int i = 0; i < l->count; ++i)
    l->status[i] = SFX_UNLOADED;
}

void loader_mark_loaded(sfx_loader_t *l, int index) {
  if (valid_index(l, index))
    l->status[index] = SFX_LOADED;
}

void loader_mark_failed(sfx_loader_t *l, int index) {
  if (valid_index(l, index))
    l->status[index] = SFX_FAILED;
}

sfx_status_t loader_status(const sfx_loader_t *l, int index) {
  if (!valid_index(l, index))
    return SFX_FAILED;
  return l->status[index];
}

int loader_loaded_count(const sfx_loader_t *l) {
  int n = 0;
  for (int i = 0; i < l->count; ++i)
    if (l->status[i] == SFX_LOADED)
      n++;
  return n;
}

int loader_failed_count(const sfx_loader_t *l) {
  int n = 0;
  for (int i = 0; i < l->count; ++i)
    if (l->status[i] == SFX_FAILED)
      n++;
  return n;
}

bool loader_ready(const sfx_loader_t *l) {
  return l->count > 0 && loader_loaded_count(l) == l->count;
}
