/**
 * @file load_test.c
 * @brief Tests for loading a run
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
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER
 * DEALINGS IN THE SOFTWARE.
 */

#include "load.h"
#include "save.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

// Path used by every case.
#define PATH "build/t.sav"

/**
 * @brief Save some values and load them over a run at 500 points
 *
 * @param a values to save
 * @param b receives the run after the load
 * @return status
 */
static load_status_t reload(save_t a, save_t *b) {
  *b = (save_t){500, 2, 1};
  assert(save_write(PATH, &a));
  return load_game(b, PATH);
}

/**
 * @brief Whether a run is still the one from before the load
 *
 * @param s run
 * @return true when unchanged
 */
static bool untouched(const save_t *s) {
  return s->score == 500 && s->level == 2 && s->lives == 1;
}

/**
 * @brief Good values load, up to the five lives of easy and the cap of nine
 *
 * @param none
 * @return none
 */
static void test_ok(void) {
  save_t b;
  assert(reload((save_t){7, 2, 3}, &b) == LOAD_OK && b.score == 7);
  assert(reload((save_t){10, 2, 5}, &b) == LOAD_OK && b.lives == 5);
  assert(reload((save_t){0, 11, 9}, &b) == LOAD_OK && b.level == 11);
}

/**
 * @brief A missing file is reported and leaves the run alone
 *
 * @param none
 * @return none
 */
static void test_missing(void) {
  save_t b = {500, 2, 1};
  assert(load_game(&b, "build/nothing.sav") == LOAD_MISSING);
  assert(untouched(&b));
}

/**
 * @brief A complete file with impossible values is refused
 *
 * @param a values to save
 * @return none
 */
static void check_bad(save_t a) {
  save_t b;
  assert(reload(a, &b) == LOAD_BAD && untouched(&b));
}

/**
 * @brief One bad field is enough
 *
 * @param none
 * @return none
 */
static void test_range(void) {
  check_bad((save_t){-1, 1, 3});
  check_bad((save_t){0, 0, 3}), check_bad((save_t){0, 12, 3});
  check_bad((save_t){0, 1, 0}), check_bad((save_t){0, 1, 10});
}

/**
 * @brief A damaged file is bad, not missing
 *
 * @param none
 * @return none
 */
static void test_damaged(void) {
  save_t b = {500, 2, 1};
  FILE *f = fopen(PATH, "wb");
  assert(f != NULL && fputs("this is not a save", f) >= 0);
  fclose(f);
  assert(load_game(&b, PATH) == LOAD_BAD && untouched(&b));
}

/**
 * @brief Every status has its own message
 *
 * @param none
 * @return none
 */
static void test_name(void) {
  assert(strcmp(load_status_name(LOAD_OK), "loaded") == 0);
  assert(strcmp(load_status_name(LOAD_MISSING), "no save file") == 0);
  assert(strcmp(load_status_name(LOAD_BAD), "save file is damaged") == 0);
}

int main(void) {
  test_ok(), test_missing(), test_range(), test_damaged(), test_name();
  return 0;
}
