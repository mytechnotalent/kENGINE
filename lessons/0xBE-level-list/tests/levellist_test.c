/**
 * @file levellist_test.c
 * @brief Tests for level list navigation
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

#include "campaign.h"
#include "levellist.h"
#include <assert.h>
#include <stddef.h>
#include <string.h>

/**
 * @brief Build a sample campaign
 *
 * @param c campaign
 * @return none
 */
static void make_campaign(campaign_t *c) {
  campaign_init(c);
  campaign_add(c, "dungeon");
  campaign_add(c, "ruins");
  campaign_add(c, "boss");
}

/**
 * @brief Init selects first
 *
 * @param none
 * @return none
 */
static void test_init(void) {
  campaign_t c;
  levellist_t l;
  make_campaign(&c);
  levellist_init(&l, &c);
  assert(levellist_index(&l) == 0);
  assert(strcmp(levellist_selected(&l), "dungeon") == 0);
}

/**
 * @brief Next moves one level down
 *
 * @param none
 * @return none
 */
static void test_next(void) {
  campaign_t c;
  levellist_t l;
  make_campaign(&c);
  levellist_init(&l, &c);
  levellist_next(&l);
  assert(levellist_index(&l) == 1);
}

/**
 * @brief Next on the last level goes back to the first
 *
 * @param none
 * @return none
 */
static void test_next_wraps(void) {
  campaign_t c;
  levellist_t l = {&c, 2};
  make_campaign(&c);
  levellist_next(&l);
  assert(levellist_index(&l) == 0);
}

/**
 * @brief Previous on the first level goes to the last
 *
 * @param none
 * @return none
 */
static void test_prev_wraps(void) {
  campaign_t c;
  levellist_t l = {&c, 0};
  make_campaign(&c);
  levellist_prev(&l);
  assert(levellist_index(&l) == 2);
  assert(strcmp(levellist_selected(&l), "boss") == 0);
}

/**
 * @brief An empty campaign has no selected level
 *
 * @param none
 * @return none
 */
static void test_empty(void) {
  campaign_t c;
  levellist_t l;
  campaign_init(&c);
  levellist_init(&l, &c);
  levellist_next(&l), levellist_prev(&l);
  assert(levellist_selected(&l) == NULL);
}

int main(void) {
  test_init(), test_next();
  test_next_wraps(), test_prev_wraps();
  test_empty();
  return 0;
}
