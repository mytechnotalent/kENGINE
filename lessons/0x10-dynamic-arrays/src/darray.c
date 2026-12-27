/**
 * @file darray.c
 * @brief The growable array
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

#include "darray.h"
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

// Offset of a value that is not stored in the array.
#define OUTSIDE SIZE_MAX

/**
 * @brief Address of slot i, live or not
 *
 * @param a array
 * @param i index
 * @return byte address
 */
static unsigned char *darray_slot(const darray_t *a, int i) {
  return (unsigned char *)a->data + (size_t)i * a->elem;
}

/**
 * @brief Capacity after one growth
 *
 * @param a array
 * @return doubled capacity, or DARRAY_FIRST
 */
static int next_capacity(const darray_t *a) {
  return a->capacity ? a->capacity * 2 : DARRAY_FIRST;
}

/**
 * @brief Reallocate storage for a new capacity
 *
 * @param a array
 * @param cap new capacity in elements
 * @return new storage, or NULL on overflow or out of memory
 */
static void *grow_data(const darray_t *a, int cap) {
  if ((size_t)cap > SIZE_MAX / a->elem)
    return NULL;
  return realloc(a->data, (size_t)cap * a->elem);
}

/**
 * @brief Double the capacity, keeping the elements
 *
 * @param a array
 * @return true on success
 */
static bool darray_grow(darray_t *a) {
  int cap = next_capacity(a);
  void *data;
  if ((data = grow_data(a, cap)) == NULL)
    return false;
  a->data = data, a->capacity = cap;
  return true;
}

/**
 * @brief Byte offset of an address inside the live elements
 *
 * @param a array
 * @param value address to look for
 * @return offset in bytes, or OUTSIDE when the address is elsewhere
 */
static size_t offset_of(const darray_t *a, const void *value) {
  uintptr_t base = (uintptr_t)a->data, v = (uintptr_t)value;
  bool inside = v >= base && v - base < (size_t)a->count * a->elem;
  return inside ? (size_t)(v - base) : OUTSIDE;
}

/**
 * @brief Where a value lives now that the storage may have moved
 *
 * @param a array
 * @param value address before growing
 * @param off offset from offset_of
 * @return address to copy from
 */
static const void *value_now(const darray_t *a, const void *value, size_t off) {
  return off == OUTSIDE ? value : (const unsigned char *)a->data + off;
}

void darray_init(darray_t *a, size_t elem) {
  a->data = NULL;
  a->count = 0;
  a->capacity = 0;
  a->elem = elem;
}

void darray_free(darray_t *a) {
  free(a->data);
  a->data = NULL;
  a->count = 0;
  a->capacity = 0;
}

void darray_clear(darray_t *a) { a->count = 0; }

void *darray_push(darray_t *a, const void *value) {
  size_t off = offset_of(a, value);
  if (a->count == a->capacity && !darray_grow(a))
    return NULL;
  const void *from = value_now(a, value, off);
  return memcpy(darray_slot(a, a->count++), from, a->elem);
}

void *darray_at(darray_t *a, int i) {
  if (i < 0 || i >= a->count)
    return NULL;
  return darray_slot(a, i);
}
