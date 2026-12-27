/**
 * @file log.c
 * @brief The ring-buffer logger
 * @author Kevin Thomas
 * @date 2026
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

#include "log.h"
#include <assert.h>
#include <stdio.h>

// Stored messages, used as a ring.
static log_line_t lines[LOG_LINES];
// Index of the oldest message.
static int start;
// Number of stored messages.
static int count;
// Lowest level that is stored.
static log_severity_t minimum;

void log_init(void) {
  log_clear();
  minimum = SEV_INFO;
}

void log_set_min(log_severity_t min) {
  assert(min >= 0 && min < SEV_COUNT);
  minimum = min;
}

log_severity_t log_min(void) { return minimum; }

void log_clear(void) { start = 0, count = 0; }

int log_count(void) { return count; }

/**
 * @brief Slot for the next message, dropping the oldest when full
 *
 * @param none
 * @return slot index
 */
static int next_slot(void) {
  if (count < LOG_LINES)
    return (start + count++) % LOG_LINES;
  int slot = start;
  start = (start + 1) % LOG_LINES;
  return slot;
}

bool log_add(log_severity_t level, const char *text) {
  if (level < minimum)
    return false;
  log_line_t *l = &lines[next_slot()];
  l->level = level;
  snprintf(l->text, LOG_MAX, "%s", text);
  return true;
}

const log_line_t *log_at(int i) {
  if (i < 0 || i >= count)
    return NULL;
  return &lines[(start + i) % LOG_LINES];
}
