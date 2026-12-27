/**
 * @file flags_test.c
 * @brief Tests the search for flags and targets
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

#include "flags.h"
#include <assert.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

/**
 * @brief The longest fitting name explains a flag
 *
 * @param none
 * @return none
 */
static void test_find(void) {
  assert(strcmp(flag_find("-Isrc")->name, "-I") == 0);
  assert(strcmp(flag_find("-lm")->name, "-l") == 0);
  assert(strcmp(flag_find("-Wpedantic")->name, "-Wpedantic") == 0);
  assert(flag_find("-Zunknown") == NULL && flag_find("--libs") == NULL);
  assert(target_find("test") != NULL && target_find("tes") == NULL);
}

/**
 * @brief Only lines for the compiler count, and options of other programs do
 * not
 *
 * @param none
 * @return none
 */
static void test_flags(void) {
  tally_t t = {0};
  char text[] = "# CFLAGS -g\nCFLAGS := -std=c11 -O2,-lm\n\trm -rf build\n"
                "\t$(CC) $(shell x --libs) -Zap -O0 a.c\n";
  flags_scan(&t, text, 7);
  assert(t.count == 4 && tally_find(&t, "-Zap")->first == 7);
  assert(tally_find(&t, "-O")->lessons == 1 && !tally_find(&t, "-g"));
}

/**
 * @brief Variables, recipes and patterns are not targets
 *
 * @param none
 * @return none
 */
static void test_targets(void) {
  tally_t t = {0};
  char a[] = "all: x\nname:= y\n\ttest: no\nbuild/%_test: z\nclean:";
  char b[] = "clean:\n\trm x\n";
  targets_scan(&t, a, 1), targets_scan(&t, b, 2);
  const tally_row_t *r = tally_find(&t, "clean");
  assert(t.count == 2 && r != NULL && r->lessons == 2 && r->first == 1);
}

int main(void) {
  test_find();
  test_flags();
  test_targets();
  printf("flags: find, flags, targets: ok\n");
  return 0;
}
