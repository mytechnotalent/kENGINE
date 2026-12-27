/**
 * @file review_test.c
 * @brief Tests of the comparison with an earlier measurement
 * @author Kevin Thomas
 * @date December 26, 2026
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

#include "review.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

// File written by the tests.
#define FILE_NAME "build/review_test.txt"

/**
 * @brief Verdict for one value when the earlier one was 100
 *
 * @param value new value
 * @return verdict with a noise of 15 percent
 */
static verdict_t judge(float value) {
  results_t before = {0};
  assert(results_add(&before, "walls", 100.0f));
  return review(&before, &(result_t){value, "walls"}, 15.0f);
}

/**
 * @brief Only a difference larger than the noise counts
 *
 * @param none
 * @return none
 */
static void test_verdict(void) {
  assert(judge(100.0f) == VERDICT_SAME && judge(114.0f) == VERDICT_SAME);
  assert(judge(86.0f) == VERDICT_SAME && judge(84.0f) == VERDICT_BETTER);
  assert(judge(116.0f) == VERDICT_WORSE && judge(1000.0f) == VERDICT_WORSE);
  results_t none = {0};
  assert(review(&none, &(result_t){1, "new"}, 15.0f) == VERDICT_NEW);
  assert(strcmp(verdict_name(VERDICT_WORSE), "WORSE") == 0);
}

/**
 * @brief What was saved can be loaded, names with spaces too
 *
 * @param none
 * @return none
 */
static void test_file(void) {
  results_t a = {0}, b = {0};
  results_add(&a, "The Archive", 0.21f), results_add(&a, "memory in MB", 55.6f);
  assert(results_save(&a, FILE_NAME) && results_load(&b, FILE_NAME));
  assert(b.count == 2 && results_find(&b, "The Archive")->value == 0.21f);
  assert(results_find(&b, "memory in MB")->value == 55.6f);
  assert(results_find(&b, "The") == NULL && remove(FILE_NAME) == 0);
}

/**
 * @brief A missing file and a folder that does not exist are errors
 *
 * @param none
 * @return none
 */
static void test_no_file(void) {
  results_t r = {0};
  assert(!results_load(&r, "no/such/file") &&
         !results_save(&r, "no/such/file"));
}

/**
 * @brief Whether a file with this text can be loaded
 *
 * @param text text
 * @return answer of results_load
 */
static bool loads(const char *text) {
  results_t r;
  FILE *f = fopen(FILE_NAME, "w");
  assert(f != NULL);
  fputs(text, f), fclose(f);
  bool ok = results_load(&r, FILE_NAME);
  return remove(FILE_NAME), ok;
}

/**
 * @brief Damaged files are refused
 *
 * @param none
 * @return none
 */
static void test_damaged(void) {
  assert(loads("1.5 walls\n") && loads("1.5 walls"));
  assert(!loads("") && !loads("walls 1.5\n") && !loads("1.5\n"));
  assert(!loads("1.5 walls\n???\n"));
}

/**
 * @brief A full list takes nothing more, a long name is cut
 *
 * @param none
 * @return none
 */
static void test_full(void) {
  results_t r = {0};
  for (int i = 0; i < RESULT_MAX; ++i)
    assert(results_add(&r, "a name that is much too long for the field", 1));
  assert(!results_add(&r, "one more", 1) && r.count == RESULT_MAX);
  assert(strlen(r.list[0].name) == RESULT_NAME - 1);
}

int main(void) {
  test_verdict(), test_file(), test_no_file(), test_damaged(), test_full();
  puts("review: every test passed");
  return 0;
}
