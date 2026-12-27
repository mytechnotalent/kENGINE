/**
 * @file count.h
 * @brief Header for counting what is in C files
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

#ifndef COUNT_H
#define COUNT_H

#include <stdbool.h>
#include <stdint.h>

// Most different files that can be told apart.
#define SEEN_MAX 32768

/**
 * @brief What is counted
 */
typedef enum {
  N_FILES,     // Files that end in .c or .h.
  N_LINES,     // All lines.
  N_CODE,      // Lines with code: no comments, strings alone or # lines.
  N_FUNCTIONS, // Functions with a body.
  N_TESTS,     // Files in a folder named tests.
  N_CHECKS,    // Calls of assert.
  N_KINDS,     // Number of kinds.
} number_t;

/**
 * @brief Numbers for a group of files, indexed by number_t
 */
typedef struct {
  int n[N_KINDS]; // One number per kind.
} count_t;

/**
 * @brief Files that were seen, by a number made from their text
 */
typedef struct {
  uint64_t marks[SEEN_MAX]; // One number per different file.
  int count;                // How many there are.
} seen_t;

/**
 * @brief Count one file
 *
 * @param path path of the file
 * @param text its content, blanked by this call
 * @return the numbers of this file
 */
count_t count_file(const char *path, char *text);

/**
 * @brief Add the numbers of one group to another
 *
 * @param sum numbers that grow
 * @param c numbers to add
 * @return none
 */
void count_add(count_t *sum, const count_t *c);

/**
 * @brief Remember a file by its text
 *
 * @param s files seen before
 * @param text content of the file
 * @return true when no file with this text was seen before
 */
bool seen_first(seen_t *s, const char *text);

#endif // COUNT_H
