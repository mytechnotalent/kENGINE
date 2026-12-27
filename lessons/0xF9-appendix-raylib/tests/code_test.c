/**
 * @file code_test.c
 * @brief Tests the search for names in code and prose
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

#include "code.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

/**
 * @brief Everything that is not code turns into spaces of the same length
 *
 * @param none
 * @return none
 */
static void test_blank(void) {
  char a[] = "a(\"b(\\\"c\"); // d(\n/* e(\n */ f('\\'');";
  char b[] = "a(       );      \n     \n    f(    );";
  code_blank(a);
  assert(strcmp(a, b) == 0);
}

/**
 * @brief A macro over two lines is no code
 *
 * @param none
 * @return none
 */
static void test_macro(void) {
  char c[] = "#define A \\\n  B()\nC();";
  code_blank(c);
  assert(strchr(c, 'B') == NULL && strstr(c, "\nC();") != NULL);
}

/**
 * @brief Damaged code does not lead the search out of the text
 *
 * @param none
 * @return none
 */
static void test_open_end(void) {
  char a[] = "x /* never closed", b[] = "\"never closed", c[] = "'\\";
  code_blank(a), code_blank(b), code_blank(c);
  assert(strspn(a + 1, " ") == strlen(a) - 1);
  assert(strspn(b, " ") == strlen(b) && strspn(c, " ") == strlen(c));
}

/**
 * @brief Listings of a chapter are wiped, its sentences stay
 *
 * @param none
 * @return none
 */
static void test_prose(void) {
  char t[] = "one\n```c\ntwo\n```\nthree\n```\nfour";
  prose_blank(t);
  assert(strstr(t, "one") && strstr(t, "three"));
  assert(!strstr(t, "two") && !strstr(t, "four") && !strchr(t, '`'));
}

/**
 * @brief Names are found, numbers are not, and calls are told apart
 *
 * @param none
 * @return none
 */
static void test_words(void) {
  const char *at = "0x1F + Fade (c1)";
  char w[WORD_LEN];
  bool call;
  assert(next_word(&at, w, &call) && strcmp(w, "Fade") == 0 && call);
  assert(next_word(&at, w, &call) && strcmp(w, "c1") == 0 && !call);
  assert(!next_word(&at, w, &call) && !next_word(&at, w, &call));
}

int main(void) {
  test_blank(), test_macro();
  test_open_end();
  test_prose();
  test_words();
  printf("code: blank, open end, prose, words: ok\n");
  return 0;
}
