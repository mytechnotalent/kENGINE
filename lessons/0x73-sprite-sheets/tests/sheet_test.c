/**
 * @file sheet_test.c
 * @brief Tests for sprite sheet metadata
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

#include "sheet.h"
#include <assert.h>
#include <string.h>

/**
 * @brief A sheet starts with no tags
 *
 * @param none
 * @return none
 */
static void test_init(void) {
  sheet_t s;
  sheet_init(&s, 32, 32, 4, 8);
  assert(s.count == 8 && s.tag_count == 0 && s.columns == 4);
  sheet_init(&s, 32, 32, 0, 8);
  assert(s.columns == 1);
}

/**
 * @brief A sheet with the demo layout
 *
 * @param none
 * @return sheet
 */
static sheet_t make_sheet(void) {
  sheet_t s;
  sheet_init(&s, 32, 32, 4, 8);
  return s;
}

/**
 * @brief Tags are named, bounded and findable
 *
 * @param none
 * @return none
 */
static void test_tags(void) {
  sheet_t s = make_sheet();
  assert(sheet_add_tag(&s, "walk", 0, 4, 8.0f, true) == 0);
  assert(sheet_add_tag(&s, "hit", 4, 2, 12.0f, false) == 1);
  assert(sheet_find(&s, "hit") == 1);
  assert(sheet_find(&s, "nope") == -1);
  assert(sheet_add_tag(&s, "x", 0, 0, 1.0f, true) == -1);
}

/**
 * @brief Cell rectangles follow the grid
 *
 * @param none
 * @return none
 */
/**
 * @brief Assert one frame's cell origin
 *
 * @param s sheet
 * @param frame frame index
 * @param x expected x
 * @param y expected y
 * @return none
 */
static void check(const sheet_t *s, int frame, float x, float y) {
  Rectangle r = sheet_rect(s, frame);
  assert(r.x == x && r.y == y);
}

/**
 * @brief Cells follow the grid and are empty out of range
 *
 * @param none
 * @return none
 */
static void test_rect(void) {
  sheet_t s;
  sheet_init(&s, 32, 32, 4, 8);
  check(&s, 0, 0, 0);
  check(&s, 5, 32, 32);
  assert(sheet_rect(&s, 8).width == 0);
}

/**
 * @brief Tags must lie inside the sheet, and time before zero shows the first
 * frame
 *
 * @param none
 * @return none
 */
static void test_ranges(void) {
  sheet_t s = make_sheet();
  assert(sheet_add_tag(&s, "past", 6, 3, 1.0f, true) == -1);
  assert(sheet_add_tag(&s, "neg", -1, 2, 1.0f, true) == -1);
  int last = sheet_add_tag(&s, "last", 6, 2, 1.0f, true);
  assert(last == 0 && sheet_frame(&s, last, -1.5f) == 6);
}

/**
 * @brief Looping tags wrap
 *
 * @param none
 * @return none
 */
static void test_frame_walk(void) {
  sheet_t s = make_sheet();
  int walk = sheet_add_tag(&s, "walk", 0, 4, 10.0f, true);
  assert(sheet_frame(&s, walk, 0.0f) == 0);
  assert(sheet_frame(&s, walk, 0.45f) == 0);
  assert(sheet_frame(&s, walk, 0.5f) == 1);
  assert(sheet_frame(&s, walk, 10.0f) == 0);
}

/**
 * @brief One-shot tags clamp and bad tags are safe
 *
 * @param none
 * @return none
 */
static void test_frame_hit(void) {
  sheet_t s = make_sheet();
  int hit = sheet_add_tag(&s, "hit", 4, 2, 10.0f, false);
  assert(sheet_frame(&s, hit, 10.0f) == 5);
  assert(sheet_frame(&s, -1, 1.0f) == 0);
}

int main(void) {
  test_init(), test_tags();
  test_rect(), test_frame_walk(), test_frame_hit(), test_ranges();
  return 0;
}
