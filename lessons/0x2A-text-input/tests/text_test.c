/**
 * @file text_test.c
 * @brief Tests for the editable text buffer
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

#include "text.h"
#include <assert.h>
#include <string.h>

/**
 * @brief Check the buffer invariant
 *
 * @param t text
 * @return none
 */
static void check(const text_t *t) {
  assert(t->len == (int)strlen(t->chars));
  assert(t->cursor >= 0 && t->cursor <= t->len);
}

/**
 * @brief A new buffer is empty
 *
 * @param none
 * @return none
 */
static void test_init(void) {
  text_t t = {0};
  text_init(&t);
  assert(t.len == 0 && t.cursor == 0 && t.chars[0] == '\0');
}

/**
 * @brief Inserting at the end builds a string
 *
 * @param none
 * @return none
 */
static void test_insert_end(void) {
  text_t t = {0};
  assert(text_insert(&t, 'a') && text_insert(&t, 'b'));
  assert(strcmp(t.chars, "ab") == 0 && t.cursor == 2);
  check(&t);
}

/**
 * @brief Inserting mid-string shifts the rest right
 *
 * @param none
 * @return none
 */
static void test_insert_middle(void) {
  text_t t = {0};
  text_set(&t, "ac");
  text_left(&t);
  assert(text_insert(&t, 'b'));
  assert(strcmp(t.chars, "abc") == 0 && t.cursor == 2);
}

/**
 * @brief The buffer stops at TEXT_MAX
 *
 * @param none
 * @return none
 */
static void test_full(void) {
  text_t t = {0};
  for (int i = 0; i < TEXT_MAX; ++i)
    assert(text_insert(&t, 'x'));
  assert(!text_insert(&t, 'y'));
  assert(t.len == TEXT_MAX);
  check(&t);
}

/**
 * @brief Backspace does nothing at the start and joins elsewhere
 *
 * @param none
 * @return none
 */
static void test_backspace(void) {
  text_t t = {0};
  assert(!text_backspace(&t));
  text_set(&t, "abc");
  text_left(&t);
  assert(text_backspace(&t));
  assert(strcmp(t.chars, "ac") == 0);
}

/**
 * @brief Delete does nothing at the end and removes elsewhere
 *
 * @param none
 * @return none
 */
static void test_delete(void) {
  text_t t = {0};
  assert(!text_delete(&t));
  text_set(&t, "abc");
  text_home(&t);
  assert(text_delete(&t));
  assert(strcmp(t.chars, "bc") == 0);
}

/**
 * @brief Cursor moves stop at the ends
 *
 * @param none
 * @return none
 */
static void test_cursor(void) {
  text_t t = {0};
  text_set(&t, "ab");
  text_left(&t), text_left(&t), text_left(&t);
  assert(t.cursor == 0);
  text_right(&t), text_right(&t), text_right(&t);
  assert(t.cursor == 2);
}

/**
 * @brief Home and end jump to the ends
 *
 * @param none
 * @return none
 */
static void test_home_end(void) {
  text_t t = {0};
  text_set(&t, "ab");
  text_home(&t);
  assert(t.cursor == 0);
  text_end(&t);
  assert(t.cursor == 2);
}

/**
 * @brief Set truncates and puts the cursor at the end
 *
 * @param none
 * @return none
 */
static void test_set(void) {
  char big[TEXT_MAX + 10];
  text_t t = {0};
  memset(big, 'x', sizeof(big) - 1);
  big[sizeof(big) - 1] = '\0';
  text_set(&t, big);
  assert(t.len == TEXT_MAX && t.cursor == TEXT_MAX);
}

int main(void) {
  test_init(), test_insert_end(), test_insert_middle();
  test_full(), test_backspace(), test_delete();
  test_cursor(), test_home_end(), test_set();
  return 0;
}
