/**
 * @file plist_test.c
 * @brief Tests for the Info.plist writer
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

#include "plist.h"
#include <assert.h>
#include <string.h>

// Output buffer for the plist.
static char buf[PLIST_MAX];

/**
 * @brief Bundle identifiers are validated
 *
 * @param none
 * @return none
 */
static void test_ids(void) {
  assert(app_id_ok("com.kengine.game"));
  assert(app_id_ok("a.b-c.d1"));
}

/**
 * @brief Malformed bundle identifiers are rejected
 *
 * @param none
 * @return none
 */
static void test_ids_reject(void) {
  assert(!app_id_ok("nokengine"));
  assert(!app_id_ok(".com.x"));
  assert(!app_id_ok("com.x."));
  assert(!app_id_ok("Com.X"));
  assert(!app_id_ok("com x"));
}

/**
 * @brief Versions are digits and dots
 *
 * @param none
 * @return none
 */
static void test_versions(void) {
  assert(version_ok("1"));
  assert(version_ok("1.0.2"));
}

/**
 * @brief Malformed versions are rejected
 *
 * @param none
 * @return none
 */
static void test_versions_reject(void) {
  assert(!version_ok(""));
  assert(!version_ok(".1"));
  assert(!version_ok("1."));
  assert(!version_ok("1.0.0.0.0.0"));
  assert(!version_ok("1.a"));
}

/**
 * @brief XML special characters are escaped
 *
 * @param none
 * @return none
 */
static void test_escape(void) {
  char out[32];
  assert(xml_escape("a&b<c", out, sizeof(out)) == 12);
  assert(strcmp(out, "a&amp;b&lt;c") == 0);
  assert(xml_escape("plain", out, sizeof(out)) == 5);
  assert(xml_escape("&&&&&&", out, 8) == -1);
}

/**
 * @brief Whether the plist buffer contains a piece of text
 *
 * @param text text
 * @return nonzero when found
 */
static int has(const char *text) { return strstr(buf, text) != NULL; }

/**
 * @brief The generated plist carries the executable name
 *
 * @param none
 * @return none
 */
static void test_write(void) {
  app_info_t info = {"My Game", "game", "com.kengine.game", "1.2.3"};
  int n = plist_write(buf, sizeof(buf), &info);
  assert(n > 0 && n < PLIST_MAX);
  assert(has("<string>game</string>"));
}

/**
 * @brief The generated plist carries the version and the name
 *
 * @param none
 * @return none
 */
static void test_write_values(void) {
  app_info_t info = {"My Game", "game", "com.kengine.game", "1.2.3"};
  plist_write(buf, sizeof(buf), &info);
  assert(has("<string>1.2.3</string>"));
  assert(has("My Game"));
}

/**
 * @brief Names are escaped inside the plist
 *
 * @param none
 * @return none
 */
static void test_write_escape(void) {
  app_info_t info = {"A&B", "g", "com.kengine.g", "1.0"};
  plist_write(buf, sizeof(buf), &info);
  assert(strstr(buf, "A&amp;B") != NULL);
}

/**
 * @brief A small buffer reports failure
 *
 * @param none
 * @return none
 */
static void test_small(void) {
  app_info_t info = {"N", "g", "com.kengine.g", "1.0"};
  assert(plist_write(buf, 16, &info) >= 16);
}

int main(void) {
  test_ids(), test_ids_reject();
  test_versions(), test_versions_reject();
  test_escape(), test_write(), test_write_values();
  test_write_escape(), test_small();
  return 0;
}
