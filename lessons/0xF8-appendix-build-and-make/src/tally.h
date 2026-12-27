/**
 * @file tally.h
 * @brief Header for counting names per lesson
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

#ifndef TALLY_H
#define TALLY_H

// Most different names one tally holds.
#define TALLY_MAX 1024
// Longest name in bytes, with its terminator.
#define TALLY_NAME 64

/**
 * @brief One name and where it was seen
 */
typedef struct {
  char name[TALLY_NAME]; // The name.
  int lessons;           // Number of lessons that use it.
  int first;             // First lesson that uses it.
  int last;              // Last lesson counted.
} tally_row_t;

/**
 * @brief Names with their counts, in the order they were first seen
 */
typedef struct {
  tally_row_t rows[TALLY_MAX]; // The names.
  int count;                   // How many there are.
} tally_t;

/**
 * @brief Count a name, once for each lesson
 *
 * @param t tally, all zeros at the start
 * @param name name
 * @param lesson lesson number, never smaller than in the call before
 * @return none
 */
void tally_add(tally_t *t, const char *name, int lesson);

/**
 * @brief Find a name
 *
 * @param t tally
 * @param name name
 * @return its row, or NULL
 */
const tally_row_t *tally_find(const tally_t *t, const char *name);

#endif // TALLY_H
