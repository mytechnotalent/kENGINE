/**
 * @file save.h
 * @brief Header for saving a run in the KENG format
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

#ifndef SAVE_H
#define SAVE_H

#include <stdbool.h>

// Save format version.
#define SAVE_VERSION 1
// Largest file the reader accepts, in bytes.
#define SAVE_MAX 256
// Bytes in the payload of the STAT chunk: three 32-bit values.
#define SAVE_STAT_SIZE 12
// Bytes in a whole save: 12 header, 8 chunk header, 12 payload, 4 CRC.
#define SAVE_SIZE 36

/**
 * @brief The part of a run that survives a restart
 */
typedef struct {
  int score; // Points.
  int level; // Level number, from 1.
  int lives; // Lives left.
} save_t;

/**
 * @brief Write a save file, replacing the old one only when the new one is
 * complete
 *
 * @param path file path
 * @param s data
 * @return true when the whole file reached the disk
 */
bool save_write(const char *path, const save_t *s);

/**
 * @brief Read and check a save file
 *
 * @param path file path
 * @param s receives the data, unchanged on failure
 * @return true when the file is a complete KENG save
 */
bool save_read(const char *path, save_t *s);

#endif // SAVE_H
