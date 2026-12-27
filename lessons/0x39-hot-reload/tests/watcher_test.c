/**
 * @file watcher_test.c
 * @brief Tests for the file modification watcher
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

#include "watcher.h"
#include <assert.h>

/**
 * @brief The first valid time is a baseline, not a change
 *
 * @param none
 * @return none
 */
static void test_baseline(void) {
  watcher_t w;
  watch_init(&w);
  assert(!w.valid);
  assert(!watch_update(&w, 100));
  assert(w.valid && w.last == 100);
}

/**
 * @brief The same time is not a change
 *
 * @param none
 * @return none
 */
static void test_same(void) {
  watcher_t w;
  watch_init(&w);
  watch_update(&w, 100);
  assert(!watch_update(&w, 100));
}

/**
 * @brief Any different time counts, newer or older
 *
 * @param none
 * @return none
 */
static void test_changed(void) {
  watcher_t w;
  watch_init(&w);
  watch_update(&w, 100);
  assert(watch_update(&w, 101) && w.last == 101);
  assert(watch_update(&w, 50) && w.last == 50);
}

/**
 * @brief A missing file, time 0 or less, is ignored
 *
 * @param none
 * @return none
 */
static void test_invalid(void) {
  watcher_t w;
  watch_init(&w);
  watch_update(&w, 100);
  assert(!watch_update(&w, 0) && !watch_update(&w, -1));
  assert(w.last == 100);
  assert(!watch_update(&w, 100));
}

/**
 * @brief Times past the year 2038 do not fit an int and still work
 *
 * @param none
 * @return none
 */
static void test_large(void) {
  watcher_t w;
  watch_init(&w);
  watch_update(&w, 4294967396L);
  assert(w.last == 4294967396L);
  assert(watch_update(&w, 100));
}

int main(void) {
  test_baseline(), test_same();
  test_changed(), test_invalid(), test_large();
  return 0;
}
