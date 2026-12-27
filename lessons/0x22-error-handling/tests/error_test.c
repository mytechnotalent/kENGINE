/**
 * @file error_test.c
 * @brief Tests for error codes and settings parsing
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

#include "error.h"
#include "textfile.h"
#include <assert.h>
#include <string.h>

/**
 * @brief Names and texts exist for every code
 *
 * @param none
 * @return none
 */
static void test_names(void) {
  assert(strcmp(err_name(ERR_IO), "io") == 0);
  assert(strlen(err_text(ERR_RANGE)) > 0);
  assert(strcmp(err_name((err_t)99), "?") == 0);
}

/**
 * @brief Only ERR_NONE counts as success
 *
 * @param none
 * @return none
 */
static void test_ok(void) {
  assert(err_ok(ERR_NONE));
  assert(!err_ok(ERR_IO));
}

/**
 * @brief Dimensions parse and validate
 *
 * @param none
 * @return none
 */
static void test_parse(void) {
  int v = 0;
  assert(parse_dim("640", &v) == ERR_NONE && v == 640);
  assert(parse_dim("abc", &v) == ERR_PARSE);
  assert(parse_dim("12x", &v) == ERR_PARSE);
  assert(parse_dim("0", &v) == ERR_RANGE);
  assert(parse_dim("10000", &v) == ERR_RANGE);
}

/**
 * @brief Whitespace around a number is allowed, including a newline
 *
 * @param none
 * @return none
 */
static void test_parse_space(void) {
  int v = 0;
  assert(parse_dim("640\n", &v) == ERR_NONE && v == 640);
  assert(parse_dim(" 480 \r\n", &v) == ERR_NONE && v == 480);
  assert(parse_dim("6 40", &v) == ERR_PARSE && v == 480);
}

/**
 * @brief A valid file loads both values
 *
 * @param none
 * @return none
 */
static void test_load(void) {
  settings_t s = {0};
  assert(file_write("build/ok.cfg", "width = 640\nheight = 480\n"));
  assert(settings_load(&s, "build/ok.cfg") == ERR_NONE);
  assert(s.width == 640 && s.height == 480);
}

/**
 * @brief A missing file is an IO error
 *
 * @param none
 * @return none
 */
static void test_load_missing(void) {
  settings_t s = {0};
  assert(settings_load(&s, "build/none.cfg") == ERR_IO);
}

/**
 * @brief Bad text is a parse error, bad numbers a range error
 *
 * @param none
 * @return none
 */
static void test_load_bad(void) {
  settings_t s = {0};
  assert(file_write("build/bad.cfg", "width = x\nheight = 1\n"));
  assert(settings_load(&s, "build/bad.cfg") == ERR_PARSE);
  assert(file_write("build/range.cfg", "width = 1\nheight = 0\n"));
  assert(settings_load(&s, "build/range.cfg") == ERR_RANGE);
}

/**
 * @brief Load settings from a string, by way of a file
 *
 * @param s receives the values
 * @param text file contents
 * @return error code from settings_load
 */
static err_t load_text(settings_t *s, const char *text) {
  assert(file_write("build/case.cfg", text));
  return settings_load(s, "build/case.cfg");
}

/**
 * @brief A key without a value does not borrow the next line's
 *
 * @param none
 * @return none
 */
static void test_one_line(void) {
  settings_t s = {0};
  assert(load_text(&s, "width\nheight = 480\n") == ERR_PARSE);
  assert(load_text(&s, "width = 640 junk\nheight = 480\n") == ERR_PARSE);
  assert(load_text(&s, "width =\nheight = 480\n") == ERR_PARSE);
}

/**
 * @brief Only a whole key at the start of a line counts
 *
 * @param none
 * @return none
 */
static void test_whole_key(void) {
  settings_t s = {0};
  const char *text = "# height is = 9\nmax_width = 5\nwidth2 = 6\n"
                     "  width = 640\nheight=480";
  assert(load_text(&s, text) == ERR_NONE);
  assert(s.width == 640 && s.height == 480);
}

/**
 * @brief A failed load leaves the old settings alone
 *
 * @param none
 * @return none
 */
static void test_keep_old(void) {
  settings_t s = {800, 450};
  assert(load_text(&s, "width = 1000\nheight = x\n") == ERR_PARSE);
  assert(s.width == 800 && s.height == 450);
}

int main(void) {
  test_names(), test_ok(), test_parse();
  test_parse_space(), test_load(), test_load_missing(), test_load_bad();
  test_one_line(), test_whole_key(), test_keep_old();
  return 0;
}
