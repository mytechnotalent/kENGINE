/**
 * @file review.h
 * @brief A checklist for one content text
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

#ifndef REVIEW_H
#define REVIEW_H

#include "content.h"
#include <stdbool.h>

/**
 * @brief Review result
 */
typedef struct {
  bool loaded;       // Every line became a row.
  bool valid;        // The table follows the rules.
  bool bundled;      // The text survived a trip through a package.
  int count;         // Rows loaded.
  int bad_line;      // First rejected line, 0 when none.
  const char *error; // Validation message.
} review_t;

/**
 * @brief Review a content text
 *
 * @param out result
 * @param text content text, may be NULL
 * @return true when every step passes
 */
bool review_run(review_t *out, const char *text);

#endif // REVIEW_H
