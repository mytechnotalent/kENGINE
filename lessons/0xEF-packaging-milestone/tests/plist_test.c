/**
 * @file plist_test.c
 * @brief Tests for the Info.plist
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

#include "plist.h"
#include "raylib.h"
#include "version.h"
#include <assert.h>
#include <string.h>

// File that the test writes.
#define PLIST "build/test_plist.txt"

/**
 * @brief The entries that macOS needs are there and fit the Makefile
 *
 * @param none
 * @return none
 */
static void test_values(void) {
  assert(strcmp(plist_value("CFBundleExecutable"), "kengine") == 0);
  assert(strcmp(plist_value("CFBundleIconFile"), "kENGINE") == 0);
  assert(strcmp(plist_value("CFBundlePackageType"), "APPL") == 0);
  assert(strcmp(plist_value("CFBundleVersion"), VERSION_TEXT) == 0);
  assert(strcmp(plist_value("CFBundleShortVersionString"), VERSION_TEXT) == 0);
  assert(strcmp(plist_value("NoSuchKey"), "") == 0);
}

/**
 * @brief The identifier has only letters, digits, dots and minus signs
 *
 * @param none
 * @return none
 */
static void test_identifier(void) {
  const char *all = "abcdefghijklmnopqrstuvwxyz"
                    "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.-";
  const char *id = plist_value("CFBundleIdentifier");
  assert(strchr(id, '.') != NULL && strspn(id, all) == strlen(id));
}

/**
 * @brief No text has a character that means something in XML
 *
 * @param none
 * @return none
 */
static void test_plain(void) {
  int count;
  const plist_row_t *rows = plist_rows(&count);
  for (int i = 0; i < count; ++i)
    assert(strpbrk(rows[i].value, "<>&") == NULL && rows[i].value[0] != '\0');
}

/**
 * @brief Write the file
 *
 * @param none
 * @return none
 */
static void write_file(void) {
  FILE *f = fopen(PLIST, "w");
  assert(f != NULL);
  plist_print(f), fclose(f);
}

/**
 * @brief The file has every entry and is closed at the end
 *
 * @param none
 * @return none
 */
static void test_file(void) {
  write_file();
  char *text = LoadFileText(PLIST);
  assert(strstr(text, "<key>CFBundleName</key>\n  <string>kENGINE</string>"));
  assert(strcmp(strstr(text, "</dict>"), "</dict>\n</plist>\n") == 0);
  UnloadFileText(text);
}

int main(void) {
  SetTraceLogLevel(LOG_NONE);
  test_values(), test_identifier(), test_plain(), test_file();
  puts("plist: names, version and file are right");
  return 0;
}
