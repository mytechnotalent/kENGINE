/**
 * @file log.h
 * @brief Header for the ring-buffer logger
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

#ifndef LOG_H
#define LOG_H

#include <stdbool.h>

// Maximum message length including the terminator.
#define LOG_MAX 96
// Number of messages kept.
#define LOG_LINES 64

/**
 * @brief Severity of a message
 */
typedef enum {
  SEV_INFO,  // Normal information.
  SEV_WARN,  // Something suspicious.
  SEV_ERROR, // Something failed.
  SEV_COUNT, // Number of levels, not a level.
} log_severity_t;

/**
 * @brief One stored message
 */
typedef struct {
  log_severity_t level; // Severity.
  char text[LOG_MAX];   // Message.
} log_line_t;

/**
 * @brief Start the logger with the info level
 *
 * @param none
 * @return none
 */
void log_init(void);

/**
 * @brief Set the lowest stored level
 *
 * @param min level, asserted to be valid
 * @return none
 */
void log_set_min(log_severity_t min);

/**
 * @brief Lowest stored level
 *
 * @param none
 * @return level
 */
log_severity_t log_min(void);

/**
 * @brief Store one message when it passes the filter
 *
 * @param level severity
 * @param text message, truncated to LOG_MAX - 1 characters
 * @return true when it was stored
 */
bool log_add(log_severity_t level, const char *text);

/**
 * @brief Drop every message
 *
 * @param none
 * @return none
 */
void log_clear(void);

/**
 * @brief Number of stored messages
 *
 * @param none
 * @return count
 */
int log_count(void);

/**
 * @brief One stored message, oldest first
 *
 * @param i index, 0 is the oldest kept
 * @return message, or NULL when out of range
 */
const log_line_t *log_at(int i);

#endif // LOG_H
