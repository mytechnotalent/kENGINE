/**
 * @file milestone_test.c
 * @brief Tests for content milestone complete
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

#include "milestone.h"
#include <assert.h>
#include <string.h>

// The milestone under test; static because it is large.
static content_milestone_t ms;

/**
 * @brief The campaign comes from the level rows, not from a fixed list
 *
 * @param none
 * @return none
 */
static void test_build(void) {
  assert(milestone_build(&ms, "weapon pistol 12\nlevel boss 2\n"));
  assert(ms.campaign.count == 1 && ms.review.valid);
  assert(strcmp(campaign_get(&ms.campaign, 0), "boss") == 0);
}

/**
 * @brief Bad content fails
 *
 * @param none
 * @return none
 */
static void test_bad(void) {
  assert(!milestone_build(&ms, "bad line\n"));
  assert(!milestone_build(&ms, "level boss 2\nbad line\n"));
  assert(strcmp(ms.error, "content review failed") == 0);
}

/**
 * @brief The list starts at the first level row
 *
 * @param none
 * @return none
 */
static void test_list(void) {
  milestone_build(&ms, "level ruins 4\nlevel boss 2\n");
  assert(strcmp(levellist_selected(&ms.list), "ruins") == 0);
}

/**
 * @brief The shipped content passes with three levels and three maps
 *
 * @param none
 * @return none
 */
static void test_file(void) {
  assert(milestone_load(&ms, "assets/content.txt"));
  assert(ms.campaign.count == 3 && ms.maps_ok == 3);
  assert(ms.review.count == 9 && strcmp(ms.error, "ok") == 0);
}

/**
 * @brief A room count that differs from the map fails
 *
 * @param none
 * @return none
 */
static void test_rooms(void) {
  assert(!milestone_build(&ms, "level dungeon 8\n"));
  assert(strcmp(ms.error, "room count differs from the map") == 0);
}

/**
 * @brief Content without levels is not a campaign
 *
 * @param none
 * @return none
 */
static void test_no_levels(void) {
  assert(!milestone_build(&ms, "weapon pistol 12\n"));
  assert(strcmp(ms.error, "no level rows") == 0);
}

/**
 * @brief A missing file fails
 *
 * @param none
 * @return none
 */
static void test_no_file(void) {
  assert(!milestone_load(&ms, "assets/missing.txt"));
  assert(strcmp(ms.error, "content review failed") == 0);
}

int main(void) {
  test_build(), test_bad();
  test_list(), test_file();
  test_rooms(), test_no_levels();
  test_no_file();
  return 0;
}
