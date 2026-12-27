/**
 * @file release.h
 * @brief Header for the release checklist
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

#ifndef RELEASE_H
#define RELEASE_H

#include <stdbool.h>

// Longest explanation of a result, with its ending zero.
#define RELEASE_NOTE 160

/**
 * @brief A check of a lesson folder that explains its result
 */
typedef bool (*release_fn)(const char *folder, char *note);

/**
 * @brief One line of the checklist
 */
typedef struct {
  const char *name; // What must be true before a release.
  release_fn check; // Check, or NULL when a person must do it.
} release_item_t;

/**
 * @brief Number of lines on the checklist
 *
 * @param none
 * @return count
 */
int release_count(void);

/**
 * @brief One line of the checklist
 *
 * @param i line, 0 to release_count() - 1
 * @return line
 */
const release_item_t *release_item(int i);

#endif // RELEASE_H
