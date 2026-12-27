/**
 * @file campaign_test.c
 * @brief Tests for campaign content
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
#include "campaign_build.h"
#include "content_load.h"
#include <assert.h>
#include <string.h>

/**
 * @brief Init makes empty campaign
 *
 * @param none
 * @return none
 */
static void test_init(void) {
  campaign_t c;
  campaign_init(&c);
  assert(c.count == 0);
  assert(!campaign_valid(&c));
}

/**
 * @brief Add and get work
 *
 * @param none
 * @return none
 */
static void test_add(void) {
  campaign_t c;
  campaign_init(&c);
  assert(campaign_add(&c, "dungeon"));
  assert(strcmp(campaign_get(&c, 0), "dungeon") == 0);
}

/**
 * @brief Bad names are rejected
 *
 * @param none
 * @return none
 */
static void test_bad(void) {
  campaign_t c;
  campaign_init(&c);
  assert(!campaign_add(&c, NULL));
  assert(!campaign_add(&c, ""));
}

/**
 * @brief The campaign takes the level rows of the content file in order
 *
 * @param none
 * @return none
 */
static void test_from_file(void) {
  content_table_t t;
  load_report_t r;
  campaign_t c;
  assert(content_load_file(&t, "assets/content.txt", &r));
  assert(campaign_from_table(&c, &t) == 3 && campaign_valid(&c));
  assert(strcmp(campaign_get(&c, 2), "boss") == 0);
}

/**
 * @brief A table without level rows makes an empty campaign
 *
 * @param none
 * @return none
 */
static void test_no_levels(void) {
  content_table_t t;
  campaign_t c;
  content_init(&t);
  content_add(&t, "medkit", CONTENT_ITEM, 25);
  assert(campaign_from_table(&c, &t) == 0 && !campaign_valid(&c));
}

int main(void) {
  test_init(), test_add();
  test_bad(), test_from_file();
  test_no_levels();
  return 0;
}
