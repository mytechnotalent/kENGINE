/**
 * @file wad.h
 * @brief Header for reading and writing WAD files
 * @author Kevin Thomas
 * @date December 26, 2026
 *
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

#ifndef WAD_H
#define WAD_H

#include <stdbool.h>
#include <stdint.h>

// Bytes in the header and in one entry of the directory.
#define WAD_HEADER 12
#define WAD_ENTRY 16
// Bytes in a lump name, without a terminator.
#define WAD_NAME 8
// Largest file this lesson builds.
#define WAD_MAX 4096

/**
 * @brief A WAD file in memory
 */
typedef struct {
  uint8_t bytes[WAD_MAX]; // The file.
  int size;               // Bytes used.
} wad_t;

/**
 * @brief One lump to write, or one that was found
 */
typedef struct {
  char name[WAD_NAME + 1]; // Name with a terminator.
  const uint8_t *data;     // First byte.
  int size;                // Bytes.
} lump_t;

/**
 * @brief Write a number, lowest byte first
 *
 * @param at destination
 * @param value number
 * @param bytes 2 or 4
 * @return none
 */
void wad_put(uint8_t *at, int32_t value, int bytes);

/**
 * @brief Read a number, lowest byte first
 *
 * @param at source
 * @param bytes 2 or 4
 * @return number with its sign
 */
int32_t wad_get(const uint8_t *at, int bytes);

/**
 * @brief Build a PWAD: header, lumps, directory
 *
 * @param w file, replaced when there is room
 * @param lumps lumps in order
 * @param count number of lumps
 * @return false when the file would not fit
 */
bool wad_build(wad_t *w, const lump_t *lumps, int count);

/**
 * @brief Number of lumps in a file
 *
 * @param w file
 * @return count, or -1 when this is not a complete WAD file
 */
int wad_count(const wad_t *w);

/**
 * @brief Look at one entry of the directory
 *
 * @param w file for which wad_count was not negative
 * @param i index from 0
 * @param out receives the lump, its data points into the file
 * @return false when the index or the entry is bad
 */
bool wad_lump(const wad_t *w, int i, lump_t *out);

/**
 * @brief Find the last lump with a name
 *
 * @param w file
 * @param name name
 * @return index, or -1
 */
int wad_find(const wad_t *w, const char *name);

#endif // WAD_H
