/**
 * @file bugs_test.c
 * @brief Regression tests of the bug log
 * @author Kevin Thomas
 * @date December 26, 2026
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

#include "bugs.h"
#include "raylib.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

/**
 * @brief Every entry is complete
 *
 * @param b entry
 * @return none
 */
static void test_entry(const bug_t *b) {
  assert(strlen(b->title) > 0 && strlen(b->where) > 0);
  assert(strlen(b->symptom) > 0 && strlen(b->cause) > 0);
  assert(strlen(b->fix) > 0);
}

/**
 * @brief The bug is gone, and its test would notice the old rule
 *
 * @param b entry
 * @return none
 */
static void test_bug(const bug_t *b) {
  test_entry(b);
  assert(b->fixed());
  assert(!b->before());
  printf("bug stays fixed: %s\n", b->title);
}

int main(void) {
  SetTraceLogLevel(LOG_NONE);
  assert(bugs_count() == 6);
  for (int i = 0; i < bugs_count(); ++i)
    test_bug(bugs_get(i));
  return 0;
}
