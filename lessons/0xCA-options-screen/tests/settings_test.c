/**
 * @file settings_test.c
 * @brief Tests for the options and their file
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

#include "settings.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

// File used by the tests.
#define PATH "build/settings.cfg"

/**
 * @brief Write a file with the given text
 *
 * @param text content
 * @return none
 */
static void put(const char *text) {
  FILE *f = fopen(PATH, "w");
  assert(f != NULL && fputs(text, f) >= 0);
  assert(fclose(f) == 0);
}

/**
 * @brief Load a text over the start values
 *
 * @param text content of the file
 * @return settings
 */
static settings_t load(const char *text) {
  settings_t s;
  put(text), settings_reset(&s);
  assert(settings_load(&s, PATH));
  return s;
}

/**
 * @brief Whether every option has its start value
 *
 * @param s settings
 * @return true when nothing was changed
 */
static bool untouched(const settings_t *s) {
  for (int i = 0; i < OPT_COUNT; ++i)
    if (s->value[i] != OPTIONS[i].start)
      return false;
  return true;
}

/**
 * @brief One option stops at both ends, also after a huge step
 *
 * @param o option
 * @return none
 */
static void check_limits(option_t o) {
  settings_t s;
  settings_reset(&s), settings_change(&s, o, 2000000000);
  assert(s.value[o] == OPTIONS[o].max);
  settings_change(&s, o, -2000000000);
  assert(s.value[o] == OPTIONS[o].min);
}

/**
 * @brief One step changes one option by one
 *
 * @param none
 * @return none
 */
static void test_step(void) {
  settings_t s;
  settings_reset(&s), assert(untouched(&s));
  settings_change(&s, OPT_VIEW, 1);
  assert(s.value[OPT_VIEW] == 15 && s.value[OPT_VOLUME] == 7);
}

/**
 * @brief Whether the file has exactly this text
 *
 * @param want expected content
 * @return true when equal
 */
static bool holds(const char *want) {
  char text[99] = {0};
  FILE *f = fopen(PATH, "r");
  assert(f != NULL && fread(text, 1, 98, f) > 0 && fclose(f) == 0);
  return strcmp(text, want) == 0;
}

/**
 * @brief The file is plain text and brings every value back
 *
 * @param none
 * @return none
 */
static void test_file(void) {
  settings_t s, back;
  settings_reset(&s), settings_reset(&back), settings_change(&s, OPT_VOLUME, 2);
  assert(settings_save(&s, PATH) && settings_load(&back, PATH));
  assert(memcmp(&s, &back, sizeof(s)) == 0);
  assert(holds("volume 9\nsensitivity 8\nview 14\nfullscreen 0\n"));
}

/**
 * @brief Values outside the limits are moved to the nearest limit
 *
 * @param none
 * @return none
 */
static void test_edited(void) {
  settings_t s = load("view 900\nvolume -3\nsensitivity 99999999999\n");
  assert(s.value[OPT_VIEW] == 20 && s.value[OPT_VOLUME] == 0);
  assert(s.value[OPT_SENSITIVITY] == 20 && s.value[OPT_FULLSCREEN] == 0);
}

/**
 * @brief Unknown names, missing numbers and nonsense change nothing
 *
 * @param none
 * @return none
 */
static void test_nonsense(void) {
  settings_t s = load("volumes 3\nvolume\nvolume loud\n\n\t\x01 = ?\n");
  assert(untouched(&s));
  s = load(""), assert(untouched(&s));
}

/**
 * @brief A missing file keeps the start values, a bad folder cannot be written
 *
 * @param none
 * @return none
 */
static void test_missing(void) {
  settings_t s;
  settings_reset(&s);
  assert(!settings_load(&s, "build/none.cfg") && untouched(&s));
  assert(!settings_save(&s, "build/none/settings.cfg"));
}

int main(void) {
  for (int i = 0; i < OPT_COUNT; ++i)
    check_limits((option_t)i);
  test_step(), test_file();
  test_edited(), test_nonsense(), test_missing();
  printf("settings: limits, file, edited file, nonsense: ok\n");
  return 0;
}
