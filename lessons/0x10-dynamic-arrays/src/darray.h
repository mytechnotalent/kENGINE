/**
 * @file darray.h
 * @brief Header for the growable array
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

#ifndef DARRAY_H
#define DARRAY_H

#include <stddef.h>

// Capacity of a new array once it first grows.
#define DARRAY_FIRST 8

/**
 * @brief A growable array of fixed-size elements
 */
typedef struct {
  void *data;   // Element storage.
  int count;    // Live elements.
  int capacity; // Allocated elements.
  size_t elem;  // Size of one element in bytes.
} darray_t;

/**
 * @brief Start an empty array
 *
 * @param a array
 * @param elem size of one element in bytes
 * @return none
 */
void darray_init(darray_t *a, size_t elem);

/**
 * @brief Release the storage
 *
 * @param a array
 * @return none
 */
void darray_free(darray_t *a);

/**
 * @brief Drop every element but keep the storage
 *
 * @param a array
 * @return none
 */
void darray_clear(darray_t *a);

/**
 * @brief Copy one element to the end, growing when full
 *
 * @param a array
 * @param value address of the element to copy, may be inside this array
 * @return pointer to the stored copy, or NULL when out of memory
 */
void *darray_push(darray_t *a, const void *value);

/**
 * @brief Address of one element
 *
 * @param a array
 * @param i index
 * @return element address, or NULL when out of range
 */
void *darray_at(darray_t *a, int i);

#endif // DARRAY_H
