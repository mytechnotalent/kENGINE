/**
 * @file page.h
 * @brief Header for text that goes to the screen or into a document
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

#ifndef PAGE_H
#define PAGE_H

#include <stdbool.h>

// Room for the text of one page in bytes.
#define PAGE_MAX (1024 * 1024)

/**
 * @brief Text that grows line by line
 */
typedef struct {
  char text[PAGE_MAX]; // The text, always terminated.
  int length;          // Bytes used.
  bool cut;            // True when something did not fit.
} page_t;

/**
 * @brief Add formatted text to the end of a page
 *
 * @param p page, all zeros at the start
 * @param format printf format
 * @param ... values for the format
 * @return none
 */
void page_add(page_t *p, const char *format, ...);

/**
 * @brief Put a page into a document, between two marker lines
 *
 * The markers are <!-- begin NAME --> and <!-- end NAME -->.
 *
 * @param p page
 * @param path document
 * @param name NAME in the markers
 * @return false when a marker is missing or the file cannot be written
 */
bool page_splice(const page_t *p, const char *path, const char *name);

/**
 * @brief Print a page, or put it into a document
 *
 * @param p page
 * @param path document, or NULL to print
 * @param name NAME in the markers
 * @return true on success
 */
bool page_show(const page_t *p, const char *path, const char *name);

#endif // PAGE_H
