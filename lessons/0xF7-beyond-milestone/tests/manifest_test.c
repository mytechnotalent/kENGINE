/**
 * @file manifest_test.c
 * @brief Tests of the list of files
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

#include "campaign.h"
#include "manifest.h"
#include "raylib.h"
#include "textfile.h"
#include <assert.h>
#include <string.h>

// Files written by the tests.
#define ROOT "build"
#define SAMPLE "manifest_test.dat"
#define LIST "build/manifest_test.txt"

// List under test.
static manifest_t m;

/**
 * @brief Write the sample file
 *
 * @param text text
 * @return none
 */
static void put(const char *text) { assert(file_write(ROOT "/" SAMPLE, text)); }

/**
 * @brief Missing, longer and changed files are told apart from good ones
 *
 * @param none
 * @return none
 */
static void test_state(void) {
  const asset_t *a = m.list;
  put("walls"), assert(manifest_add(&m, ROOT, SAMPLE) && a->size == 5);
  assert(manifest_state(a, ROOT) == ASSET_GOOD);
  put("wells"), assert(manifest_state(a, ROOT) == ASSET_CHANGED);
  put("walls!"), assert(manifest_state(a, ROOT) == ASSET_CHANGED);
  remove(ROOT "/" SAMPLE), assert(manifest_state(a, ROOT) == ASSET_MISSING);
}

/**
 * @brief The message names the missing file
 *
 * @param none
 * @return none
 */
static void test_message(void) {
  char text[200];
  FILE *f = fopen(LIST, "w");
  assert(f != NULL && manifest_check(&m, ROOT, f) == 1 && fclose(f) == 0);
  assert(file_read(LIST, text, sizeof(text)) > 0);
  assert(strcmp(text, "missing: " SAMPLE "\n") == 0);
}

/**
 * @brief Whether a list with this text can be loaded
 *
 * @param text text
 * @return answer of manifest_load
 */
static bool loads(const char *text) {
  assert(file_write(LIST, text));
  bool ok = manifest_load(&m, LIST);
  return remove(LIST), ok;
}

/**
 * @brief A list survives the way through a file
 *
 * @param none
 * @return none
 */
static void test_list(void) {
  assert(loads("0000000a 5 assets/a.png\nffffffff 7 assets/b.png\n"));
  assert(m.count == 2 && m.list[0].crc == 10 && m.list[1].size == 7);
  assert(manifest_save(&m, LIST) && manifest_load(&m, LIST) && m.count == 2);
  assert(m.list[1].crc == 0xffffffffu);
  assert(strcmp(m.list[1].path, "assets/b.png") == 0 && remove(LIST) == 0);
}

/**
 * @brief A list that is empty, damaged or not there is refused
 *
 * @param none
 * @return none
 */
static void test_bad_list(void) {
  assert(!loads("") && !loads("0000000a assets/a.png\n") && !loads("?\n"));
  assert(!manifest_load(&m, "no/such/file"));
}

/**
 * @brief Whether the list has a path
 *
 * @param path path
 * @return true when it is there
 */
static bool listed(const char *path) {
  for (int i = 0; i < m.count; ++i)
    if (strcmp(m.list[i].path, path) == 0)
      return true;
  return false;
}

/**
 * @brief Every file in the folder and every level is in the list
 *
 * @param none
 * @return none
 */
static void test_complete(void) {
  assert(manifest_load(&m, MANIFEST_FILE));
  FilePathList l = LoadDirectoryFilesEx("assets", ".png;.ogg;.json;.cfg", true);
  assert((int)l.count == m.count);
  for (unsigned i = 0; i < l.count; ++i)
    assert(listed(l.paths[i]));
  UnloadDirectoryFiles(l);
}

/**
 * @brief The files of the game fit their list, other folders do not
 *
 * @param none
 * @return none
 */
static void test_game(void) {
  for (int i = 0; i < CAMPAIGN_COUNT; ++i)
    assert(listed(CAMPAIGN[i].file));
  assert(manifest_ready(".", stdout) && !manifest_ready("tests", stdout));
  printf("manifest: %d files are listed and good\n", m.count);
}

int main(void) {
  SetTraceLogLevel(LOG_WARNING);
  test_state(), test_message(), test_list(), test_bad_list();
  test_complete(), test_game();
  puts("manifest: every test passed");
  return 0;
}
