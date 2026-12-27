/**
 * @file textlayout_test.c
 * @brief Tests for word wrapping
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

#include "textlayout.h"
#include <assert.h>
#include <stddef.h>
#include <string.h>

/**
 * @brief One measure unit per byte
 *
 * @param text source, unused
 * @param len byte count
 * @param user unused
 * @return len
 */
static int fake_measure(const char *text, int len, void *user) {
  (void)text;
  (void)user;
  return len;
}

/**
 * @brief Assert that line i equals a string
 *
 * @param l layout
 * @param i line index
 * @param text source
 * @param want expected line
 * @return none
 */
static void line_is(const layout_t *l, int i, const char *text,
                    const char *want) {
  assert(i < l->count);
  assert(l->lines[i].len == (int)strlen(want));
  assert(strncmp(text + l->lines[i].start, want, (size_t)l->lines[i].len) == 0);
}

/**
 * @brief Empty text produces no lines
 *
 * @param none
 * @return none
 */
static void test_empty(void) {
  layout_t l;
  layout_wrap(&l, "", 10, fake_measure, NULL);
  assert(l.count == 0);
}

/**
 * @brief Text that fits is one line
 *
 * @param none
 * @return none
 */
static void test_short(void) {
  layout_t l;
  const char *t = "hello";
  layout_wrap(&l, t, 10, fake_measure, NULL);
  assert(l.count == 1);
  line_is(&l, 0, t, "hello");
}

/**
 * @brief Wrapping prefers spaces
 *
 * @param none
 * @return none
 */
static void test_words(void) {
  layout_t l;
  const char *t = "aa bb cc";
  layout_wrap(&l, t, 5, fake_measure, NULL);
  assert(l.count == 2);
  line_is(&l, 0, t, "aa bb");
  line_is(&l, 1, t, "cc");
}

/**
 * @brief A newline always ends a line
 *
 * @param none
 * @return none
 */
static void test_newline(void) {
  layout_t l;
  const char *t = "a\nb";
  layout_wrap(&l, t, 10, fake_measure, NULL);
  assert(l.count == 2);
  line_is(&l, 0, t, "a");
  line_is(&l, 1, t, "b");
}

/**
 * @brief A word longer than the width is broken
 *
 * @param none
 * @return none
 */
static void test_long_word(void) {
  layout_t l;
  const char *t = "abcdef";
  layout_wrap(&l, t, 3, fake_measure, NULL);
  assert(l.count == 2);
  line_is(&l, 0, t, "abc");
  line_is(&l, 1, t, "def");
}

/**
 * @brief A zero width still makes progress
 *
 * @param none
 * @return none
 */
static void test_zero_width(void) {
  layout_t l;
  layout_wrap(&l, "abcd", 0, fake_measure, NULL);
  assert(l.count == 4);
}

/**
 * @brief An exact fit stays on one line
 *
 * @param none
 * @return none
 */
static void test_exact(void) {
  layout_t l;
  layout_wrap(&l, "abcde", 5, fake_measure, NULL);
  assert(l.count == 1);
}

/**
 * @brief The line count is capped
 *
 * @param none
 * @return none
 */
static void test_cap(void) {
  layout_t l;
  char text[LAYOUT_MAX * 4];
  memset(text, 'x', sizeof(text) - 1);
  text[sizeof(text) - 1] = '\0';
  layout_wrap(&l, text, 1, fake_measure, NULL);
  assert(l.count == LAYOUT_MAX);
}

/**
 * @brief Each line takes every word that fits, and no more
 *
 * @param none
 * @return none
 */
static void test_greedy(void) {
  layout_t l;
  const char *t = "one two three four";
  layout_wrap(&l, t, 7, fake_measure, NULL);
  assert(l.count == 3);
  line_is(&l, 0, t, "one two"), line_is(&l, 1, t, "three");
  line_is(&l, 2, t, "four");
}

/**
 * @brief A cut inside a word backs up to the space before it
 *
 * @param none
 * @return none
 */
static void test_back_up(void) {
  layout_t l;
  const char *t = "aa bb cc";
  layout_wrap(&l, t, 4, fake_measure, NULL);
  assert(l.count == 3);
  line_is(&l, 0, t, "aa"), line_is(&l, 1, t, "bb"), line_is(&l, 2, t, "cc");
}

int main(void) {
  test_empty(), test_short(), test_words();
  test_newline(), test_long_word(), test_zero_width();
  test_exact(), test_cap(), test_greedy(), test_back_up();
  return 0;
}
