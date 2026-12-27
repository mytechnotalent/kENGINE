/**
 * @file buglog.c
 * @brief Print the bug log and run its tests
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
#include <stdio.h>

/**
 * @brief Print what is known about one bug
 *
 * @param number number for the reader, from 1
 * @param b entry
 * @return none
 */
static void print_bug(int number, const bug_t *b) {
  printf("Bug %d: %s (%s)\n", number, b->title, b->where);
  printf("  Symptom: %s\n", b->symptom);
  printf("  Cause:   %s\n  Fix:     %s\n", b->cause, b->fix);
}

/**
 * @brief Run the test of one bug on the code of today and on the old rule
 *
 * @param b entry
 * @return 1 when the bug is back, 0 when it stays fixed
 */
static int print_test(const bug_t *b) {
  bool now = b->fixed(), before = b->before();
  printf("  Test:    %s now, %s with the old rule\n\n",
         now ? "passes" : "FAILS", before ? "passes" : "fails");
  return now ? 0 : 1;
}

/**
 * @brief Print the log
 *
 * @param none
 * @return 0 when every bug stays fixed, 1 otherwise
 */
int main(void) {
  int back = 0, all, wrong = bugs_wrong_steps(true, &all);
  SetTraceLogLevel(LOG_NONE);
  for (int i = 0; i < bugs_count(); ++i)
    print_bug(i + 1, bugs_get(i)), back += print_test(bugs_get(i));
  printf("Swapped x and y: %d of %d steps were wrong\n", wrong, all);
  return back == 0 ? 0 : 1;
}
