/**
 * @file bugs.h
 * @brief Header for the bug log
 * @author Kevin Thomas
 * @date December 26, 2026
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

#ifndef BUGS_H
#define BUGS_H

#include <stdbool.h>

/**
 * @brief One entry of the bug log
 */
typedef struct {
  const char *title;    // Name of the bug.
  const char *where;    // Module or lesson it was in.
  const char *symptom;  // What the player saw.
  const char *cause;    // Why it happened.
  const char *fix;      // What was changed.
  bool (*fixed)(void);  // Regression test on the code of today.
  bool (*before)(void); // The same test with the old rule, must fail.
} bug_t;

/**
 * @brief Number of entries
 *
 * @param none
 * @return count
 */
int bugs_count(void);

/**
 * @brief One entry
 *
 * @param i entry, 0 to bugs_count() - 1
 * @return entry
 */
const bug_t *bugs_get(int i);

/**
 * @brief Try every step from every open cell of all levels
 *
 * @param old true uses the code with swapped coordinates
 * @param all receives the number of steps tried
 * @return number of steps with a wrong result
 */
int bugs_wrong_steps(bool old, int *all);

#endif // BUGS_H
