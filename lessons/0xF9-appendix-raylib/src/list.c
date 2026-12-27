/**
 * @file list.c
 * @brief Lists every raylib function the book calls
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

#include "list.h"
#include "calls.h"
#include "raylib.h"
#include <stdio.h>

// Everything found, and the text made from it.
static calls_t calls;
static page_t page;

/**
 * @brief Say on the error stream how much was found
 *
 * The error stream does not mix with the tables, so they can go to a file.
 *
 * @param used functions written
 * @param read lessons read
 * @return none
 */
static void sum_up(int used, int read) {
  fprintf(stderr, "%d of %d functions, %d lessons\n", used, calls.api.count,
          read);
}

int list_run(const char *headers, const char *lessons, const char *document) {
  SetTraceLogLevel(LOG_ERROR);
  if (!api_read(&calls.api, headers))
    return printf("no raylib headers in %s\n", headers), 1;
  int read = calls_book(&calls, lessons);
  sum_up(calls_write(&calls, &page), read);
  return page_show(&page, document, "functions") ? 0 : 1;
}
