/**
 * @file reload.h
 * @brief Swap in new content only when it is good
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

#ifndef RELOAD_H
#define RELOAD_H

#include "content.h"
#include <stdbool.h>

/**
 * @brief Hot reload state
 */
typedef struct {
  unsigned version;  // Version now in use, 0 before the first load.
  unsigned seen;     // Last version tried, good or bad.
  int loaded;        // Rows in use.
  int reloads;       // Successful loads.
  int bad_line;      // Line that failed, 0 when none.
  const char *error; // Result of the last try.
} reload_state_t;

/**
 * @brief Start reload state
 *
 * @param r state
 * @return none
 */
void reload_init(reload_state_t *r);

/**
 * @brief Mix a file's time and size into one version number
 *
 * @param mod_time modification time in seconds
 * @param size size in bytes
 * @return version, never 0
 */
unsigned reload_stamp(long mod_time, long size);

/**
 * @brief Load content if the version changed, keeping the old table on any
 * error
 *
 * @param r state
 * @param t table to replace
 * @param text new source text
 * @param version version of the text, not 0
 * @return true when the table was replaced
 */
bool reload_apply(reload_state_t *r, content_table_t *t, const char *text,
                  unsigned version);

#endif // RELOAD_H
