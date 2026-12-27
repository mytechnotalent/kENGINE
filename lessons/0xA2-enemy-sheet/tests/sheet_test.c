/**
 * @file sheet_test.c
 * @brief Tests for the 256x256 enemy sheet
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
 * @brief The sheet of assets/imp.png with both tags
 *
 * @param none
 * @return sheet
 */
static sheet_t make_sheet(void) {
  sheet_t s;
  sheet_init(&s, 256, 256, 4, 8);
  assert(sheet_add_tag(&s, "idle", 0, 4, 5.0f, true) == 0);
  assert(sheet_add_tag(&s, "walk", 4, 4, 8.0f, true) == 1);
  return s;
}

/**
 * @brief Tags are found by name and an empty tag is refused
 *
 * @param none
 * @return none
 */
static void test_tags(void) {
  sheet_t s = make_sheet();
  assert(sheet_find(&s, "walk") == 1 && sheet_find(&s, "nope") == -1);
  assert(sheet_add_tag(&s, "x", 0, 0, 1.0f, true) == -1);
  assert(sheet_add_tag(&s, "x", 6, 4, 1.0f, true) == -1);
}

/**
 * @brief Frame 5 is the second one in the second row
 *
 * @param none
 * @return none
 */
static void test_rect(void) {
  sheet_t s = make_sheet();
  Rectangle r = sheet_rect(&s, 5);
  assert(r.x == 256 && r.y == 256 && r.width == 256 && r.height == 256);
  assert(sheet_rect(&s, 8).width == 0);
}

/**
 * @brief Walk shows 4, 5, 6 and 7, an eighth of a second each, then 4 again
 *
 * @param none
 * @return none
 */
static void test_walk(void) {
  sheet_t s = make_sheet();
  for (int i = 0; i < 9; ++i)
    assert(sheet_frame(&s, 1, (float)i / 8.0f + 0.01f) == 4 + i % 4);
}

/**
 * @brief A tag that does not loop stays on its last frame
 *
 * @param none
 * @return none
 */
static void test_once(void) {
  sheet_t s = make_sheet();
  int hit = sheet_add_tag(&s, "hit", 4, 2, 10.0f, false);
  assert(sheet_frame(&s, hit, 10.0f) == 5);
  assert(sheet_frame(&s, -1, 1.0f) == 0);
}

/**
 * @brief Count the solid pixels of a frame
 *
 * @param img image
 * @param r frame rectangle
 * @return count
 */
static int solid(Image img, Rectangle r) {
  int n = 0;
  for (int y = 0; y < (int)r.height; ++y)
    for (int x = 0; x < (int)r.width; ++x)
      n += GetImageColor(img, (int)r.x + x, (int)r.y + y).a == 255;
  return n;
}

/**
 * @brief The image has the size the sheet says and an imp in every frame
 *
 * @param none
 * @return none
 */
static void test_image(void) {
  sheet_t s = make_sheet();
  Image img = LoadImage("assets/imp.png");
  assert(img.width == 1024 && img.height == 512);
  for (int i = 0; i < s.count; ++i)
    assert(solid(img, sheet_rect(&s, i)) > 10000);
  UnloadImage(img);
}

/**
 * @brief The tag ranges in the code are the ones Aseprite exported
 *
 * @param none
 * @return none
 */
static void test_json(void) {
  char *text = LoadFileText("assets/imp.json");
  assert(text != NULL);
  assert(strstr(text, "\"idle\", \"from\": 0, \"to\": 3") != NULL);
  assert(strstr(text, "\"walk\", \"from\": 4, \"to\": 7") != NULL);
  UnloadFileText(text);
}

int main(void) {
  SetTraceLogLevel(LOG_WARNING);
  test_tags(), test_rect(), test_walk(), test_once();
  test_image(), test_json();
  return 0;
}
