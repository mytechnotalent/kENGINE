/**
 * @file pack.h
 * @brief Header for the asset pack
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

#ifndef PACK_H
#define PACK_H

#include <stdbool.h>

// Maximum assets.
#define PACK_MAX 8
// Maximum name length including terminator.
#define PACK_NAME 16
// Maximum packed bytes.
#define PACK_BYTES 4096

/**
 * @brief One packed asset
 */
typedef struct {
  char name[PACK_NAME]; // Asset name.
  int offset;           // Start in data.
  int size;             // Bytes.
} pack_entry_t;

/**
 * @brief Assets packed into one blob buffer
 */
typedef struct {
  pack_entry_t entries[PACK_MAX]; // Directory.
  int count;                      // Assets.
  unsigned char data[PACK_BYTES]; // Concatenated bytes.
  int used;                       // Bytes used.
} pack_t;

/**
 * @brief Empty the pack
 *
 * @param p pack
 * @return none
 */
void pack_init(pack_t *p);

/**
 * @brief Add one asset
 *
 * @param p pack
 * @param name unique asset name, shorter than PACK_NAME
 * @param bytes data to copy
 * @param size byte count
 * @return offset in the blob, or -1 on failure
 */
int pack_add(pack_t *p, const char *name, const void *bytes, int size);

/**
 * @brief Find an asset by name
 *
 * @param p pack
 * @param name asset name
 * @param size receives the byte count
 * @return pointer into the blob, or NULL
 */
const void *pack_get(const pack_t *p, const char *name, int *size);

/**
 * @brief Bytes packed so far
 *
 * @param p pack
 * @return used bytes
 */
int pack_used(const pack_t *p);

#endif // PACK_H
