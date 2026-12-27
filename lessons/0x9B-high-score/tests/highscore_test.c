/**
 * @file highscore_test.c
 * @brief Tests for the high-score table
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

#include "highscore.h"
#include <assert.h>
#include <string.h>

/**
 * @brief A fresh table is empty
 *
 * @param none
 * @return none
 */
static void test_init(void) {
  highscores_t h;
  highscore_init(&h);
  assert(highscore_count(&h) == 0);
}

/**
 * @brief Adding makes one entry
 *
 * @param none
 * @return none
 */
static void test_add(void) {
  highscores_t h;
  highscore_init(&h);
  assert(highscore_add(&h, "AAA", 100));
  assert(highscore_count(&h) == 1);
  assert(highscore_score(&h, 0) == 100);
}

/**
 * @brief Entries sort by score
 *
 * @param none
 * @return none
 */
static void test_sort(void) {
  highscores_t h;
  highscore_init(&h);
  highscore_add(&h, "BBB", 50);
  highscore_add(&h, "AAA", 100);
  assert(highscore_score(&h, 0) == 100);
  assert(strcmp(highscore_name(&h, 0), "AAA") == 0);
}

/**
 * @brief The table caps at five
 *
 * @param none
 * @return none
 */
static void test_cap(void) {
  highscores_t h;
  highscore_init(&h);
  for (int i = 0; i < 6; ++i)
    highscore_add(&h, "AAA", 10 * i);
  assert(highscore_count(&h) == HIGHSCORE_MAX);
}

/**
 * @brief A low score is rejected
 *
 * @param none
 * @return none
 */
static void test_reject(void) {
  highscores_t h;
  highscore_init(&h);
  for (int i = 0; i < HIGHSCORE_MAX; ++i)
    highscore_add(&h, "AAA", 100);
  assert(!highscore_add(&h, "BBB", 50));
}

/**
 * @brief Names are stored
 *
 * @param none
 * @return none
 */
static void test_name(void) {
  highscores_t h;
  highscore_init(&h);
  highscore_add(&h, "XYZ", 7);
  assert(strcmp(highscore_name(&h, 0), "XYZ") == 0);
}

/**
 * @brief Whether one row holds a name and a score
 *
 * @param h table
 * @param i row
 * @param name expected name
 * @param score expected score
 * @return true when both match
 */
static bool row_is(const highscores_t *h, int i, const char *name, int score) {
  return strcmp(highscore_name(h, i), name) == 0 &&
         highscore_score(h, i) == score;
}

/**
 * @brief Inserting in the middle moves names and scores down together
 *
 * @param none
 * @return none
 */
static void test_shift(void) {
  highscores_t h;
  highscore_init(&h);
  highscore_add(&h, "LOW", 10), highscore_add(&h, "TOP", 90);
  highscore_add(&h, "MID", 50);
  assert(row_is(&h, 0, "TOP", 90) && row_is(&h, 1, "MID", 50));
  assert(row_is(&h, 2, "LOW", 10));
}

/**
 * @brief Fill a table with 50, 40, 30, 20 and 10, added in rising order
 *
 * @param h table
 * @return none
 */
static void fill(highscores_t *h) {
  static const char *const NAMES[] = {"E50", "D40", "C30", "B20", "A10"};
  highscore_init(h);
  for (int i = 4; i >= 0; --i)
    highscore_add(h, NAMES[i], 50 - 10 * i);
}

/**
 * @brief A full table drops its last row and keeps the order
 *
 * @param none
 * @return none
 */
static void test_full_shift(void) {
  highscores_t h;
  fill(&h);
  assert(highscore_add(&h, "NEW", 35));
  assert(row_is(&h, 2, "NEW", 35) && row_is(&h, 4, "B20", 20));
}

/**
 * @brief Equal scores keep the older entry first, and long names are cut
 *
 * @param none
 * @return none
 */
static void test_ties_and_names(void) {
  highscores_t h;
  highscore_init(&h);
  highscore_add(&h, "OLD", 40), highscore_add(&h, "NEWEST", 40);
  assert(row_is(&h, 0, "OLD", 40) && row_is(&h, 1, "NEW", 40));
}

int main(void) {
  test_shift(), test_full_shift(), test_ties_and_names();
  test_init(), test_add();
  test_sort(), test_cap();
  test_reject(), test_name();
  return 0;
}
