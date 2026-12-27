/**
 * @file release_test.c
 * @brief Tests of the release checklist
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

#include "raylib.h"
#include "release.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

// A small folder that keeps every rule until a test breaks one.
#define FOLDER "build/release"
// Text that a finished source file has.
#define GOOD "MIT License, Copyright (c) somebody"
// Text with open work, and text with a path of one computer.
#define OPEN_WORK                                                              \
  GOOD " TO"                                                                   \
       "DO: walls"
#define OWN_PATH                                                               \
  GOOD " /Us"                                                                  \
       "ers/me/map.json"

/**
 * @brief Write a file into the small folder
 *
 * @param name path in the folder
 * @param text content
 * @return none
 */
static void put(const char *name, const char *text) {
  FILE *f = fopen(TextFormat("%s/%s", FOLDER, name), "wb");
  assert(f != NULL && fputs(text, f) >= 0 && fclose(f) == 0);
}

/**
 * @brief Build the small folder in its good state
 *
 * @param none
 * @return none
 */
static void good_folder(void) {
  MakeDirectory(FOLDER "/assets/sfx"), MakeDirectory(FOLDER "/src");
  put("assets/a.png", "\x89PNG\r\n picture"), put("assets/sfx/b.ogg", "OggS b");
  put("src/a.c", GOOD), put("src/a.h", GOOD);
  remove(FOLDER "/slot2.sav");
}

/**
 * @brief Run one line of the checklist on the small folder
 *
 * @param name beginning of the line
 * @return true when it passes
 */
static bool passes(const char *name) {
  char note[RELEASE_NOTE];
  for (int i = 0; i < release_count(); ++i)
    if (strncmp(release_item(i)->name, name, strlen(name)) == 0)
      return release_item(i)->check(FOLDER, note);
  assert(false && "no such line");
  return false;
}

/**
 * @brief A line passes on the good folder and fails after one change
 *
 * @param name beginning of the line
 * @param path file to change
 * @param text new content
 * @return none
 */
static void breaks(const char *name, const char *path, const char *text) {
  good_folder();
  assert(passes(name));
  put(path, text);
  assert(!passes(name));
}

/**
 * @brief Every check of the assets and of the folder can fail
 *
 * @param none
 * @return none
 */
static void test_files(void) {
  breaks("every picture", "assets/a.png", "GIF89a");
  breaks("every sound", "assets/sfx/b.ogg", "RIFF");
  breaks("every sound", "assets/sfx/b.ogg", "");
  breaks("no options", "slot2.sav", "KENG");
}

/**
 * @brief Every check of the sources can fail
 *
 * @param none
 * @return none
 */
static void test_sources(void) {
  breaks("every source", "src/a.h", "no words about it");
  breaks("no source", "src/a.c", OPEN_WORK);
  breaks("no source", "src/a.c", OWN_PATH);
}

/**
 * @brief Assets above two megabytes are refused
 *
 * @param none
 * @return none
 */
static void test_size(void) {
  static char big[2 * 1024 * 1024 + 1];
  memset(big, 'x', sizeof(big) - 1);
  breaks("the assets", "assets/big.png", big);
  remove(FOLDER "/assets/big.png");
  assert(passes("the assets"));
}

/**
 * @brief The game itself passes one line
 *
 * Whoever played has options and saves in the folder, so that line is left out.
 *
 * @param item line
 * @return none
 */
static void test_line(const release_item_t *item) {
  char note[RELEASE_NOTE];
  if (item->check != NULL && strncmp(item->name, "no options", 10) != 0)
    assert(item->check(".", note));
}

int main(void) {
  SetTraceLogLevel(LOG_NONE);
  test_files(), test_sources(), test_size();
  for (int i = 0; i < release_count(); ++i)
    test_line(release_item(i));
  puts("release: every check can fail, and the game passes");
  return 0;
}
