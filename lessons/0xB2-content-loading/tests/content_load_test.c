/**
 * @file content_load_test.c
 * @brief Tests for content loading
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
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER
 * DEALINGS IN THE SOFTWARE.
 */

#include "content.h"
#include "content_load.h"
#include <assert.h>
#include <string.h>

/**
 * @brief Loads valid rows
 *
 * @param none
 * @return none
 */
static void test_load(void) {
  content_table_t t;
  content_init(&t);
  int n = content_load_text(&t, "item potion 25\nenemy slime 10\n");
  assert(n == 2);
  assert(content_find(&t, "potion") == 0);
}

/**
 * @brief Bad lines are skipped
 *
 * @param none
 * @return none
 */
static void test_bad(void) {
  content_table_t t;
  content_init(&t);
  int n = content_load_text(&t, "bad line\nitem potion 25\n");
  assert(n == 1);
  assert(t.count == 1);
}

/**
 * @brief Unknown kind is skipped
 *
 * @param none
 * @return none
 */
static void test_kind(void) {
  content_table_t t;
  content_init(&t);
  int n = content_load_text(&t, "oops potion 25\n");
  assert(n == 0);
}

/**
 * @brief Null text loads nothing
 *
 * @param none
 * @return none
 */
static void test_null(void) {
  content_table_t t;
  content_init(&t);
  assert(content_load_text(&t, NULL) == 0);
}

/**
 * @brief Load a text into a fresh table
 *
 * @param text content text
 * @return loader report
 */
static load_report_t report_of(const char *text) {
  content_table_t t;
  content_init(&t);
  return content_load_report(&t, text);
}

/**
 * @brief Values with junk, a missing value, a fourth word and a huge value are
 * bad
 *
 * @param none
 * @return none
 */
static void test_values(void) {
  assert(report_of("item medkit 25abc\n").bad == 1);
  assert(report_of("item medkit\n").bad == 1);
  assert(report_of("item medkit 25 9\n").bad == 1);
  assert(report_of("item medkit 99999999999\n").bad == 1);
}

/**
 * @brief The report names the first bad line
 *
 * @param none
 * @return none
 */
static void test_first_bad(void) {
  load_report_t r = report_of("item medkit 25\n\nitm armor 50\nbad\n");
  assert(r.rows == 1 && r.bad == 2 && r.first_bad == 3);
}

/**
 * @brief Blank lines and comments are neither rows nor mistakes
 *
 * @param none
 * @return none
 */
static void test_comments(void) {
  load_report_t r = report_of("# rows\n\nitem medkit 25\n");
  assert(r.rows == 1 && r.bad == 0 && r.first_bad == 0);
}

/**
 * @brief A row after more than 512 bytes of text is still found
 *
 * @param none
 * @return none
 */
static void test_long_text(void) {
  char text[1100] = "";
  for (int i = 0; i < 100; ++i)
    strcat(text, "# comment\n");
  strcat(text, "item medkit 25");
  load_report_t r = report_of(text);
  assert(r.rows == 1 && r.bad == 0);
}

/**
 * @brief A line that is too long is one mistake and does not hide the next line
 *
 * @param none
 * @return none
 */
static void test_long_line(void) {
  char text[256];
  memset(text, 'x', 200);
  strcpy(text + 200, "\nitem medkit 25\n");
  load_report_t r = report_of(text);
  assert(r.rows == 1 && r.bad == 1 && r.first_bad == 1);
}

/**
 * @brief The content file of the lesson loads without mistakes
 *
 * @param none
 * @return none
 */
static void test_file(void) {
  content_table_t t;
  load_report_t r;
  assert(content_load_file(&t, "assets/content.txt", &r));
  assert(r.rows == 6 && content_find(&t, "brute") == 3);
  assert(!content_load_file(&t, "assets/missing.txt", &r) && r.rows == 0);
}

int main(void) {
  test_load(), test_bad();
  test_kind(), test_null();
  test_values(), test_first_bad();
  test_comments(), test_long_text();
  test_long_line(), test_file();
  return 0;
}
