/**
 * @file save.h
 * @brief Header for the versioned save file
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

#ifndef SAVE_H
#define SAVE_H

#include "raylib.h"
#include <stdbool.h>

// Save format version.
#define SAVE_VERSION 1
// Maximum encoded size in bytes.
#define SAVE_MAX 256

/**
 * @brief Everything a save file holds
 */
typedef struct {
  Vector2 pos; // Player center in screen pixels.
  int score;   // Points.
  int level;   // Level number.
} save_data_t;

/**
 * @brief Write a save file, keeping the old one if anything fails
 *
 * @param path file path
 * @param d data
 * @return true on success
 */
bool save_write(const char *path, const save_data_t *d);

/**
 * @brief Read and validate a save file
 *
 * @param path file path
 * @param d receives the data, untouched when the file is not valid
 * @return true when the file is valid
 */
bool save_read(const char *path, save_data_t *d);

#endif // SAVE_H
