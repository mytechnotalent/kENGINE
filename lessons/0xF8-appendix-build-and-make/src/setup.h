/**
 * @file setup.h
 * @brief Header for the tools the book needs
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

#ifndef SETUP_H
#define SETUP_H

#include "page.h"
#include <stdbool.h>

/**
 * @brief What the check says about one tool
 */
typedef enum {
  SETUP_OK,      // Same version as on the author's computer.
  SETUP_NEWER,   // A later version.
  SETUP_OLDER,   // An earlier version.
  SETUP_RUNS,    // It runs, but prints no version.
  SETUP_MISSING, // The command does not run.
} verdict_t;

/**
 * @brief One tool
 */
typedef struct {
  const char *name;    // Name in the report.
  const char *command; // Command that prints the version.
  const char *tested;  // Version the book was tested with.
  bool needed;         // False when only some lessons use it.
  const char *use;     // What the book does with it.
} tool_t;

/**
 * @brief Judge the output of a version command
 *
 * @param t tool
 * @param output what the command printed, or NULL when it failed
 * @param found receives the version, or an empty string
 * @return verdict
 */
verdict_t setup_judge(const tool_t *t, const char *output, char *found);

/**
 * @brief Run every version command and write one table row per tool
 *
 * @param p page
 * @return number of needed tools that are missing
 */
int setup_check(page_t *p);

#endif // SETUP_H
