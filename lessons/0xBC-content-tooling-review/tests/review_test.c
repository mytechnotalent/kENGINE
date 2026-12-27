/**
 * @file review_test.c
 * @brief Tests for content tooling review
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

#include "review.h"
#include "content_load.h"
#include <assert.h>
#include <stddef.h>

/**
 * @brief Good content passes review
 *
 * @param none
 * @return none
 */
static void test_good(void) {
  review_t r;
  assert(review_run(&r, "weapon sword 5\n"));
  assert(r.loaded && r.valid && r.bundled);
}

/**
 * @brief Bad content fails review
 *
 * @param none
 * @return none
 */
static void test_bad(void) {
  review_t r;
  assert(!review_run(&r, "bad line\n"));
  assert(!r.loaded);
}

/**
 * @brief Every row counts, the level row too
 *
 * @param none
 * @return none
 */
static void test_all_kinds(void) {
  review_t r;
  assert(review_run(&r, "item aa 1\nweapon bb 2\nlevel cc 3\n"));
  assert(r.count == 3 && r.bad_line == 0);
}

/**
 * @brief One bad line among good ones fails and is named
 *
 * @param none
 * @return none
 */
static void test_bad_line(void) {
  review_t r;
  assert(!review_run(&r, "item aa 1\noops\nitem bb 2\n"));
  assert(!r.loaded && r.valid && r.count == 2 && r.bad_line == 2);
}

/**
 * @brief Review a file
 *
 * @param path file path
 * @param r receives the result
 * @return true when it passes
 */
static bool review_file(const char *path, review_t *r) {
  char text[CONTENT_FILE_MAX];
  assert(content_read_file(path, text, sizeof(text)));
  return review_run(r, text);
}

/**
 * @brief The content file passes and the broken one names line 5
 *
 * @param none
 * @return none
 */
static void test_files(void) {
  review_t r;
  assert(review_file("assets/content.txt", &r) && r.count == 9);
  assert(!review_file("assets/broken.txt", &r) && r.bad_line == 5);
}

/**
 * @brief No text at all fails every check
 *
 * @param none
 * @return none
 */
static void test_null(void) {
  review_t r;
  assert(!review_run(&r, NULL) && !r.loaded && !r.valid && !r.bundled);
}

int main(void) {
  test_good(), test_bad();
  test_all_kinds(), test_bad_line();
  test_files(), test_null();
  return 0;
}
