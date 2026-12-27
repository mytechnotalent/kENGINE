/**
 * @file arena.c
 * @brief The bump allocator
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

#include "arena.h"
#include <stddef.h>
#include <stdint.h>

/**
 * @brief Round a size up to the arena alignment
 *
 * @param size bytes
 * @return aligned bytes
 */
static size_t align_up(size_t size) {
  return (size + (ARENA_ALIGN - 1)) & ~(size_t)(ARENA_ALIGN - 1);
}

/**
 * @brief Bytes to skip so an address becomes aligned
 *
 * @param data address
 * @return 0 to ARENA_ALIGN - 1
 */
static size_t align_skip(const void *data) {
  return (size_t)(-(uintptr_t)data & (ARENA_ALIGN - 1));
}

void arena_init(arena_t *a, void *data, size_t size) {
  size_t skip = align_skip(data);
  skip = skip < size ? skip : size;
  a->data = (unsigned char *)data + skip;
  a->size = size - skip;
  a->used = 0;
}

void *arena_alloc(arena_t *a, size_t size) {
  size_t need = align_up(size);
  if (need < size || need > a->size - a->used)
    return NULL;
  void *p = a->data + a->used;
  a->used += need;
  return p;
}

void arena_reset(arena_t *a) { a->used = 0; }

size_t arena_used(const arena_t *a) { return a->used; }

size_t arena_left(const arena_t *a) { return a->size - a->used; }
