/**
 * @file pack.h
 * @brief Named blobs held in one block of memory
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

#ifndef PACK_H
#define PACK_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

// Maximum entries.
#define PACK_MAX 16
// Maximum name length, terminator included.
#define PACK_NAME 32
// Bytes shared by all entries.
#define PACK_BYTES 65536

/**
 * @brief Where one entry lives inside the package
 */
typedef struct {
  char name[PACK_NAME]; // Entry name.
  size_t offset;        // First byte in the package data.
  size_t size;          // Number of bytes.
} pack_entry_t;

/**
 * @brief A content package
 */
typedef struct {
  pack_entry_t entries[PACK_MAX]; // Directory.
  int count;                      // Entries used.
  uint8_t data[PACK_BYTES];       // Bytes of every entry, back to back.
  size_t used;                    // Bytes used.
} pack_t;

/**
 * @brief Start an empty package
 *
 * @param p package
 * @return none
 */
void pack_init(pack_t *p);

/**
 * @brief Add an entry by copying its bytes
 *
 * @param p package
 * @param name new name, shorter than PACK_NAME
 * @param data bytes
 * @param size byte count
 * @return true when added
 */
bool pack_add(pack_t *p, const char *name, const void *data, size_t size);

/**
 * @brief Find an entry by name
 *
 * @param p package
 * @param name name
 * @return index, or -1 when missing
 */
int pack_find(const pack_t *p, const char *name);

/**
 * @brief Get an entry
 *
 * @param p package
 * @param index index
 * @return pointer, or NULL when out of range
 */
const pack_entry_t *pack_get(const pack_t *p, int index);

/**
 * @brief Bytes of an entry
 *
 * @param p package that owns the entry
 * @param e entry, may be NULL
 * @return first byte, or NULL
 */
const uint8_t *pack_data(const pack_t *p, const pack_entry_t *e);

#endif // PACK_H
