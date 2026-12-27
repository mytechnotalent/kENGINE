/**
 * @file calls.h
 * @brief Header for finding out which lesson uses which function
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

#ifndef CALLS_H
#define CALLS_H

#include "api.h"
#include "page.h"
#include <stdbool.h>

/**
 * @brief Where one function is used
 */
typedef struct {
  int lessons; // Lessons with a call.
  int first;   // First lesson with a call.
  int last;    // Last lesson counted.
  bool told;   // True when a chapter explains it.
  int teacher; // First lesson that calls it and names it in its text.
} use_t;

/**
 * @brief The functions and where they are used
 */
typedef struct {
  api_t api;           // Functions from the headers.
  use_t uses[API_MAX]; // One entry per function.
} calls_t;

/**
 * @brief Count the calls in one source file
 *
 * @param c calls
 * @param code C source, changed
 * @param lesson lesson number, never smaller than in the call before
 * @return none
 */
void calls_code(calls_t *c, char *code, int lesson);

/**
 * @brief Look for the called functions in the text of a chapter
 *
 * Call it after calls_code for every source of the same lesson.
 *
 * @param c calls
 * @param chapter Markdown, changed
 * @param lesson lesson number
 * @return none
 */
void calls_prose(calls_t *c, char *chapter, int lesson);

/**
 * @brief Read every lesson of a book
 *
 * @param c calls with the api read
 * @param folder folder with the lessons
 * @return number of lessons
 */
int calls_book(calls_t *c, const char *folder);

/**
 * @brief Write one table per group, only with functions that are used
 *
 * @param c calls
 * @param p page
 * @return number of functions written
 */
int calls_write(const calls_t *c, page_t *p);

#endif // CALLS_H
