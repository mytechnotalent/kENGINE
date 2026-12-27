/**
 * @file edit_test.c
 * @brief Tests for the bounded text line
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

#include "edit.h"
#include <assert.h>
#include <string.h>

/**
 * @brief Clear leaves an empty string
 *
 * @param none
 * @return none
 */
static void test_clear(void) {
  char line[EDIT_MAX + 1] = "hello";
  edit_clear(line);
  assert(edit_len(line) == 0);
  assert(strcmp(line, "") == 0);
}

/**
 * @brief Appends build the string in order
 *
 * @param none
 * @return none
 */
static void test_append(void) {
  char line[EDIT_MAX + 1];
  edit_clear(line);
  assert(edit_append(line, 'a'));
  assert(edit_append(line, 'b'));
  assert(strcmp(line, "ab") == 0);
}

/**
 * @brief Fill the line to capacity
 *
 * @param line buffer of EDIT_MAX + 1 bytes
 * @return none
 */
static void fill(char *line) {
  edit_clear(line);
  for (int i = 0; i < EDIT_MAX; ++i)
    assert(edit_append(line, 'x'));
}

/**
 * @brief The buffer cannot grow past EDIT_MAX characters
 *
 * @param none
 * @return none
 */
static void test_full(void) {
  char line[EDIT_MAX + 1];
  fill(line);
  assert(edit_len(line) == EDIT_MAX);
  assert(!edit_append(line, 'y'));
  assert(line[EDIT_MAX] == '\0');
}

/**
 * @brief Backspace removes one character and stops at empty
 *
 * @param none
 * @return none
 */
static void test_backspace(void) {
  char line[EDIT_MAX + 1] = "a";
  edit_backspace(line);
  assert(edit_len(line) == 0);
  edit_backspace(line);
  assert(edit_len(line) == 0);
}

int main(void) {
  test_clear();
  test_append();
  test_full();
  test_backspace();
  return 0;
}
