/**
 * @file flags.h
 * @brief Header for the flags and targets of the Makefiles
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

#ifndef FLAGS_H
#define FLAGS_H

#include "tally.h"

/**
 * @brief One flag or target the book explains
 */
typedef struct {
  const char *name;  // Start of the flag, or the whole target.
  const char *about; // What it does.
} entry_t;

/**
 * @brief Explanation of a compiler flag
 *
 * @param flag flag as written, such as -Isrc
 * @return entry, or NULL when the book does not explain it
 */
const entry_t *flag_find(const char *flag);

/**
 * @brief Explanation of a make target
 *
 * @param name target, such as test
 * @return entry, or NULL when the book does not explain it
 */
const entry_t *target_find(const char *name);

/**
 * @brief Count the compiler flags of one Makefile
 *
 * @param t tally of flags, by the name of their entry
 * @param text Makefile, changed by the search
 * @param lesson lesson number
 * @return none
 */
void flags_scan(tally_t *t, char *text, int lesson);

/**
 * @brief Count the named targets of one Makefile
 *
 * @param t tally of targets
 * @param text Makefile, changed by the search
 * @param lesson lesson number
 * @return none
 */
void targets_scan(tally_t *t, char *text, int lesson);

#endif // FLAGS_H
