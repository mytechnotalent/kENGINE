/**
 * @file qa_report.c
 * @brief Print the quality checklist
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

#include "qa.h"
#include <stdio.h>

/**
 * @brief Check one line and print it
 *
 * @param item line
 * @return 1 when it failed, 0 when it passed
 */
static int print_item(const qa_item_t *item) {
  char note[QA_NOTE] = "";
  bool ok = qa_check(item, note);
  printf("[%s] %-32s %s\n", ok ? " ok " : "FAIL", item->name, note);
  return ok ? 0 : 1;
}

/**
 * @brief Print the whole checklist
 *
 * @param none
 * @return 0 when everything passed, 1 otherwise
 */
int main(void) {
  int failed = 0;
  SetTraceLogLevel(LOG_NONE);
  for (int i = 0; i < qa_count(); ++i)
    failed += print_item(qa_item(i));
  printf("%d of %d passed\n", qa_count() - failed, qa_count());
  return failed == 0 ? 0 : 1;
}
