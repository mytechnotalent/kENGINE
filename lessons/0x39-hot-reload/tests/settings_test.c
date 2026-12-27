/**
 * @file settings_test.c
 * @brief Headless tests for the settings parser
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

#include "settings.h"
#include <assert.h>

// Settings every case starts from.
#define OLD ((settings_t){220.0f, 24.0f, {200, 48, 48, 255}})

/**
 * @brief A complete file replaces everything
 *
 * @param none
 * @return none
 */
static void test_complete(void) {
  settings_t s = OLD;
  assert(settings_parse(&s, "speed = 800\nsize = 40\ncolor = 1 2 3\n"));
  assert(s.speed == 800.0f && s.size == 40.0f);
  assert(s.color.r == 1 && s.color.g == 2 && s.color.b == 3);
  assert(s.color.a == 255);
}

/**
 * @brief Parse a bad text and check that nothing changed
 *
 * @param text file contents
 * @return none
 */
static void refuse(const char *text) {
  settings_t s = OLD;
  assert(!settings_parse(&s, text));
  assert(s.speed == 220.0f && s.size == 24.0f);
  assert(s.color.r == 200 && s.color.g == 48 && s.color.b == 48);
}

/**
 * @brief Empty, partial and half-written files change nothing
 *
 * @param none
 * @return none
 */
static void test_refuse(void) {
  refuse("");
  refuse("size = 40");
  refuse("speed = 800\nsi");
  refuse("speed = 800\nsize = 40\ncolor = 1 2");
}

/**
 * @brief Values outside the allowed ranges are pulled inside
 *
 * @param none
 * @return none
 */
static void test_limits(void) {
  settings_t s = OLD;
  assert(settings_parse(&s, "speed = -5\nsize = 400\ncolor = 1 2 3"));
  assert(s.speed == SPEED_MIN && s.size == SIZE_MAX);
  assert(settings_parse(&s, "speed = 9999\nsize = nan\ncolor = 1 2 3"));
  assert(s.speed == SPEED_MAX && s.size == SIZE_MIN);
}

int main(void) {
  test_complete(), test_refuse(), test_limits();
  return 0;
}
