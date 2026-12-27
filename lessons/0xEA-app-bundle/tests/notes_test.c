/**
 * @file notes_test.c
 * @brief Tests of the release notes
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

#include "notes.h"
#include "textfile.h"
#include <assert.h>
#include <string.h>

// Files of the test.
#define CHANGES "build/test_changes.txt"
#define OUTPUT "build/test_notes.md"

// A changes file that is not sorted by kind, and the notes made from it.
static const char INPUT[] = "# hi\nversion 2.0.0\nfixed: B.\nnew: A.\n"
                            "fixed: C.\n\nversion 1.0.0\nchanged: D.\n";
static const char WANTED[] =
    "# kENGINE release notes\n\n## Version 2.0.0\n\n### New\n\n- A.\n"
    "\n### Fixed\n\n- B.\n- C.\n\n## Version 1.0.0\n\n### Changed\n\n- D.\n";
// Notes and the text that was written.
static notes_t n;
static char out[NOTES_BYTES];

/**
 * @brief Read changes from a text
 *
 * @param text content of the changes file
 * @return true when every line made sense
 */
static bool load(const char *text) {
  assert(file_write(CHANGES, text));
  return notes_load(&n, CHANGES);
}

/**
 * @brief Changes are sorted by version and kind, comments disappear
 *
 * @param none
 * @return none
 */
static void test_sorted(void) {
  assert(load(INPUT));
  FILE *f = fopen(OUTPUT, "wb");
  assert(f != NULL);
  notes_print(&n, f), fclose(f);
  assert(file_read(OUTPUT, out, sizeof(out)) > 0);
  assert(strcmp(out, WANTED) == 0);
}

/**
 * @brief The number of a wrong line is reported
 *
 * @param none
 * @return none
 */
static void test_wrong(void) {
  assert(!load("version 1.0.0\nnew: A.\nadded: B.\n") && n.bad_line == 3);
  assert(!load("new: A.\nversion 1.0.0\n") && n.bad_line == 1);
  assert(!load("version 1.0.0\nnew:\n") && n.bad_line == 2);
  assert(!load("version 1.0.0\n") && n.bad_line == 0);
  assert(!notes_load(&n, "build/none.txt"));
}

/**
 * @brief The changes of the game can be read, and no version is empty
 *
 * @param none
 * @return none
 */
static void test_game(void) {
  int used[VERSIONS_MAX] = {0};
  assert(notes_load(&n, "changes.txt"));
  for (int i = 0; i < n.count; ++i)
    ++used[n.notes[i].version];
  for (int v = 0; v < n.version_count; ++v)
    assert(used[v] > 0);
}

int main(void) {
  test_sorted(), test_wrong(), test_game();
  puts("notes: sorted, complete, and wrong lines are found");
  return 0;
}
