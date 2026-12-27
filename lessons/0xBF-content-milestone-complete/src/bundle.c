/**
 * @file bundle.c
 * @brief Put text and files into a package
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

#include "bundle.h"
#include "pack_io.h"
#include <string.h>

bool bundle_add_text(pack_t *p, const char *name, const char *text) {
  return text != NULL && pack_add(p, name, text, strlen(text));
}

bool bundle_add_file(pack_t *p, const char *name, const char *path) {
  static uint8_t buf[PACK_BYTES + 1];
  size_t n = 0;
  return pack_read_bytes(path, buf, sizeof(buf), &n) &&
         pack_add(p, name, buf, n);
}

bool bundle_get_text(const pack_t *p, const char *name, char *dst, size_t cap) {
  const pack_entry_t *e = pack_get(p, pack_find(p, name));
  bool fits = e != NULL && e->size < cap;
  if (fits)
    memcpy(dst, pack_data(p, e), e->size);
  dst[fits ? e->size : 0] = '\0';
  return fits;
}
