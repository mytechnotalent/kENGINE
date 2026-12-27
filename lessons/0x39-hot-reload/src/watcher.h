/**
 * @file watcher.h
 * @brief Header for the file modification watcher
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

#ifndef WATCHER_H
#define WATCHER_H

#include <stdbool.h>

/**
 * @brief Last seen modification time of one file
 */
typedef struct {
  long last;  // Last modification time.
  bool valid; // Whether a baseline was recorded.
} watcher_t;

/**
 * @brief Forget the baseline
 *
 * @param w watcher
 * @return none
 */
void watch_init(watcher_t *w);

/**
 * @brief Feed the current modification time
 *
 * The first valid time records a baseline without reporting a change, so
 * the caller decides when to load the initial version.
 *
 * @param w watcher
 * @param mod_time modification time, 0 or less when unavailable
 * @return true when the time differs from the baseline
 */
bool watch_update(watcher_t *w, long mod_time);

#endif // WATCHER_H
