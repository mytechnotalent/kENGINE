/**
 * @file remap.h
 * @brief Header for index remap tables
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

#ifndef REMAP_H
#define REMAP_H

#include <stdbool.h>

// Maximum entries in a remap table.
#define REMAP_MAX 16

/**
 * @brief Index-to-index mapping
 */
typedef struct {
  unsigned char map[REMAP_MAX]; // Destination per source index.
  int count;                    // Entries tracked.
} remap_t;

/**
 * @brief Fill the table with the identity
 *
 * @param r remap
 * @param n entries, capped at REMAP_MAX
 * @return none
 */
void remap_identity(remap_t *r, int n);

/**
 * @brief Destination of one index
 *
 * @param r remap
 * @param index source index
 * @return mapped index, or index unchanged when out of range
 */
int remap_get(const remap_t *r, int index);

/**
 * @brief Point one index at another
 *
 * @param r remap
 * @param from source index
 * @param to destination index
 * @return false when either is out of range
 */
bool remap_set(remap_t *r, int from, int to);

/**
 * @brief Exchange two entries
 *
 * @param r remap
 * @param a first index
 * @param b second index
 * @return none
 */
void remap_swap(remap_t *r, int a, int b);

/**
 * @brief Rotate a range of entries left by one
 *
 * @param r remap
 * @param start first entry
 * @param len entries to rotate
 * @return none
 */
void remap_rotate(remap_t *r, int start, int len);

#endif // REMAP_H
