/**
 * @file setup_test.c
 * @brief Tests version numbers and the verdicts of the setup check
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

#include "setup.h"
#include "version.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

/**
 * @brief Versions are found in the middle of a text
 *
 * @param none
 * @return none
 */
static void test_find(void) {
  char v[VERSION_TEXT];
  assert(version_find("GNU Make 3.81\nCopyright", v) && !strcmp(v, "3.81"));
  assert(version_find("clang-2100.4.1.1)", v) && !strcmp(v, "2100.4.1.1"));
  assert(version_find("x86 build 7, v1.2", v) && !strcmp(v, "1.2"));
  assert(!version_find("sox: SoX v", v) && v[0] == '\0');
  assert(!version_find("Copyright 2006.", v) && !version_find("", v));
}

/**
 * @brief Parts are compared as numbers, not as letters
 *
 * @param none
 * @return none
 */
static void test_compare(void) {
  assert(version_compare("3.81", "3.81") == 0);
  assert(version_compare("3.9", "3.81") < 0);
  assert(version_compare("10.0", "9.9") > 0);
  assert(version_compare("6.2", "6.2.1") < 0);
  assert(version_compare("6.2.0", "6.2") == 0);
}

/**
 * @brief Every verdict has its case
 *
 * @param none
 * @return none
 */
static void test_judge(void) {
  const tool_t t = {"make", "make --version", "3.81", true, ""};
  char v[VERSION_TEXT] = "";
  assert(setup_judge(&t, "4.4.1", v) == SETUP_NEWER && v[0] == '4');
  assert(setup_judge(&t, "3.80", v) == SETUP_OLDER);
  assert(setup_judge(&t, "3.81", v) == SETUP_OK && v[0] == '3');
  assert(setup_judge(&t, "make", v) == SETUP_RUNS && !v[0]);
}

/**
 * @brief A command that fails means the tool is missing
 *
 * @param none
 * @return none
 */
static void test_missing(void) {
  const tool_t t = {"make", "make --version", "3.81", true, ""};
  char v[VERSION_TEXT] = "9.9";
  assert(setup_judge(&t, NULL, v) == SETUP_MISSING && !v[0]);
}

int main(void) {
  test_find();
  test_compare();
  test_judge(), test_missing();
  printf("setup: find, compare, judge: ok\n");
  return 0;
}
