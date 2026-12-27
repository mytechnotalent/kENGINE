/**
 * @file pack_io.h
 * @brief Turn a package into bytes and back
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

#ifndef PACK_IO_H
#define PACK_IO_H

#include "pack.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

// Bytes before the first entry: magic and count.
#define PACK_HEADER 6
// Bytes per entry besides name and data: name length and data length.
#define PACK_ENTRY 5
// Largest file a package can become.
#define PACK_FILE_MAX                                                          \
  (PACK_HEADER + PACK_MAX * (PACK_ENTRY + PACK_NAME) + PACK_BYTES)

/**
 * @brief Write a package to a buffer
 *
 * @param p package
 * @param buf destination
 * @param cap buffer capacity
 * @return bytes written, or 0 on failure
 */
size_t pack_write(const pack_t *p, uint8_t *buf, size_t cap);

/**
 * @brief Read a package from a buffer
 *
 * @param p package, empty after a failure
 * @param buf source
 * @param size exact number of source bytes
 * @return true on success
 */
bool pack_read(pack_t *p, const uint8_t *buf, size_t size);

/**
 * @brief Read a whole binary file, refusing one that does not fit
 *
 * @param path file path
 * @param buf destination
 * @param cap buffer capacity, one more than the largest file accepted
 * @param size receives the byte count
 * @return true when the whole file was read
 */
bool pack_read_bytes(const char *path, uint8_t *buf, size_t cap, size_t *size);

/**
 * @brief Save a package to a file
 *
 * @param p package
 * @param path file path
 * @return true when every byte was written
 */
bool pack_save(const pack_t *p, const char *path);

/**
 * @brief Load a package from a file
 *
 * @param p package, empty after a failure
 * @param path file path
 * @return true on success
 */
bool pack_load(pack_t *p, const char *path);

#endif // PACK_IO_H
