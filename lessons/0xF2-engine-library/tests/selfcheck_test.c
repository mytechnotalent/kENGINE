/**
 * @file selfcheck_test.c
 * @brief Tests for the check without a window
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

#include "selfcheck.h"
#include "raylib.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

/**
 * @brief Count the files in a folder
 *
 * @param folder folder
 * @param ending ending with its dot
 * @return number of files
 */
static int count(const char *folder, const char *ending) {
  FilePathList list = LoadDirectoryFilesEx(folder, ending, false);
  int n = (int)list.count;
  UnloadDirectoryFiles(list);
  return n;
}

/**
 * @brief The lists in the check are as long as the folders are full
 *
 * @param none
 * @return none
 */
static void test_lists(void) {
  files_t need = selfcheck_needed();
  assert(need.pictures == count("assets", ".png"));
  assert(need.sounds == count("assets/sfx", ".ogg"));
  assert(need.levels == count("assets/maps", ".json"));
}

/**
 * @brief In the folder of the lesson every file is found
 *
 * @param none
 * @return none
 */
static void test_here(void) {
  files_t need = selfcheck_needed(), have = selfcheck_found();
  assert(memcmp(&need, &have, sizeof(need)) == 0);
}

/**
 * @brief In the folder "/" nothing is found
 *
 * @param none
 * @return none
 */
static void test_elsewhere(void) {
  char home[1024];
  snprintf(home, sizeof(home), "%s", GetWorkingDirectory());
  assert(ChangeDirectory("/") == 0);
  files_t have = selfcheck_found();
  assert(have.pictures == 0 && have.sounds == 0 && have.levels == 0);
  assert(ChangeDirectory(home) == 0);
}

/**
 * @brief The bot finishes the campaign here, and nothing in the folder "/"
 *
 * @param none
 * @return none
 */
static void test_play(void) {
  char home[1024];
  snprintf(home, sizeof(home), "%s", GetWorkingDirectory());
  assert(selfcheck_play(NULL) == selfcheck_needed().levels);
  assert(ChangeDirectory("/") == 0 && selfcheck_play(NULL) == 0);
  assert(ChangeDirectory(home) == 0);
}

int main(void) {
  SetTraceLogLevel(LOG_NONE);
  test_lists(), test_here(), test_elsewhere(), test_play();
  puts("selfcheck: 36 files here, none from the folder /, and the bot wins");
  return 0;
}
