/**
 * @file tooling_test.c
 * @brief Tests for content tooling milestone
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

#include "tooling.h"
#include "content_load.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

/**
 * @brief Build loads and validates
 *
 * @param none
 * @return none
 */
static void test_build(void) {
  tooling_t t;
  const char *text = "item potion 25\n"
                     "enemy slime 10\n";
  assert(tooling_build(&t, text));
  assert(tooling_ready(&t));
  assert(t.table.count == 2);
}

/**
 * @brief Bad text fails
 *
 * @param none
 * @return none
 */
static void test_bad(void) {
  tooling_t t;
  assert(!tooling_build(&t, "bad line\n"));
}

/**
 * @brief Duplicate content fails validation
 *
 * @param none
 * @return none
 */
static void test_duplicate(void) {
  tooling_t t;
  const char *text = "item potion 25\n"
                     "item potion 25\n";
  assert(!tooling_build(&t, text));
}

/**
 * @brief Bundle contains entry
 *
 * @param none
 * @return none
 */
static void test_bundle(void) {
  tooling_t t;
  const char *text = "item potion 25\n";
  tooling_build(&t, text);
  assert(t.bundle.count == 1);
}

/**
 * @brief A failed build forgets the content of an earlier one
 *
 * @param none
 * @return none
 */
static void test_build_clears(void) {
  static tooling_t t;
  tooling_init(&t);
  assert(!tooling_ready(&t));
  assert(tooling_build(&t, "item medkit 25\n") && tooling_ready(&t));
  assert(!tooling_build(&t, "bad line\n") && !tooling_ready(&t));
}

/**
 * @brief A good update replaces the content
 *
 * @param none
 * @return none
 */
static void test_update(void) {
  static tooling_t t;
  tooling_init(&t);
  assert(tooling_update(&t, "item medkit 25\n", 10));
  assert(tooling_update(&t, "item medkit 30\n", 12));
  assert(t.table.entries[0].value == 30 && t.reload.reloads == 2);
}

/**
 * @brief A bad update keeps the old content and names the line
 *
 * @param none
 * @return none
 */
static void test_bad_update(void) {
  static tooling_t t;
  tooling_init(&t);
  tooling_update(&t, "item medkit 25\n", 10);
  assert(!tooling_update(&t, "itm medkit 30\n", 11) && tooling_ready(&t));
  assert(t.table.entries[0].value == 25 && t.reload.bad_line == 1);
}

/**
 * @brief Sixteen rows, the most a table holds, go through the package
 *
 * @param none
 * @return none
 */
static void test_sixteen(void) {
  static tooling_t t;
  char text[512] = "";
  for (int i = 0; i < CONTENT_MAX; ++i)
    snprintf(text + strlen(text), 32, "item medkit%d %d\n", i, i);
  assert(tooling_build(&t, text) && t.table.count == CONTENT_MAX);
}

/**
 * @brief A text larger than a content file is refused
 *
 * @param none
 * @return none
 */
static void test_too_large(void) {
  static tooling_t t;
  static char text[CONTENT_FILE_MAX + 1];
  memset(text, '\n', CONTENT_FILE_MAX);
  assert(!tooling_build(&t, text) && !tooling_ready(&t));
}

int main(void) {
  test_build(), test_bad();
  test_duplicate(), test_bundle();
  test_build_clears(), test_update();
  test_bad_update(), test_sixteen(), test_too_large();
  return 0;
}
