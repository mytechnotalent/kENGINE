/**
 * @file credits_test.c
 * @brief Tests of the credits and their place in the shell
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

#include "credits.h"
#include "shell.h"
#include "version.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

// One frame in seconds.
#define FRAME (1.0f / 60.0f)

/**
 * @brief Whether a text is somewhere in the credits
 *
 * @param text text
 * @return true when a line contains it
 */
static bool named(const char *text) {
  for (int i = 0; i < credits_count(); ++i)
    if (strstr(credits_line(i), text) != NULL)
      return true;
  return false;
}

/**
 * @brief Author, library, tools and version are named
 *
 * @param none
 * @return none
 */
static void test_names(void) {
  assert(named("Kevin Thomas") && named("raylib") && named("MIT License"));
  assert(named("clang") && named("Aseprite") && named("Python"));
  assert(named("Tiled") && named("SoX") && named(VERSION_TEXT));
  assert(!named("LMMS") && !named("usic"));
}

/**
 * @brief Seconds until the credits are over
 *
 * @param fast true while the key is held
 * @return seconds
 */
static float length(bool fast) {
  credits_t c = {0};
  int frames = 1;
  while (!credits_tick(&c, fast, FRAME))
    ++frames;
  return (float)frames * FRAME;
}

/**
 * @brief The text starts below the screen and ends above it
 *
 * @param none
 * @return none
 */
static void test_scroll(void) {
  credits_t c = {0};
  int last = credits_count() - 1;
  assert(credits_height(&c, 0) == 1.0f && credits_height(&c, last) > 2.0f);
  while (!credits_tick(&c, false, FRAME))
    assert(credits_height(&c, last) > -0.1f);
  assert(credits_height(&c, 0) < 0.0f && credits_height(&c, last) < 0.0f);
}

/**
 * @brief The credits take about half a minute, or a quarter of that
 *
 * @param none
 * @return none
 */
static void test_length(void) {
  float slow = length(false), fast = length(true);
  printf("credits: %d lines, %.1f s, %.1f s with the key held\n",
         credits_count(), slow, fast);
  assert(slow > 20.0f && slow < 40.0f);
  assert(fabsf(slow / fast - 4.0f) < 0.05f);
}

/**
 * @brief Press Enter on a row of the title menu
 *
 * @param text text of the row
 * @return screen after that
 */
static screen_t choose(const char *text) {
  shell_t s = {SCR_TITLE, 0, false};
  int count, row;
  const row_t *rows = shell_rows(SCR_TITLE, &count);
  while (s.pick < count - 1 && strcmp(rows[s.pick].text, text) != 0)
    ++s.pick;
  return shell_input(&s, (press_t){.enter = true}, &row), s.screen;
}

/**
 * @brief Both ways into the credits, and the way out
 *
 * @param none
 * @return none
 */
static void test_shell(void) {
  assert(choose("Credits") == SCR_CREDITS);
  assert(shell_next(SCR_ENDING) == SCR_CREDITS);
  assert(shell_next(SCR_CREDITS) == SCR_TITLE);
  assert(shell_next(SCR_INTRO) == SCR_PLAY);
  assert(shell_next(SCR_TALLY) == SCR_PLAY);
}

int main(void) {
  test_names(), test_scroll(), test_length(), test_shell();
  puts("credits: every test passed");
  return 0;
}
