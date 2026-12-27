/**
 * @file count_test.c
 * @brief Tests the counter with a small book
 * @author Kevin Thomas
 * @date December 26, 2026
 *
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

#include "book.h"
#include "raylib.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

// Path of a chapter, seen from the folder of the lessons.
#define CHAPTER(name) "../CHAPTERS/chapter-" name ".md"

// A file with two functions, one declaration, one struct and three checks.
#define SOURCE                                                                 \
  "#include <a.h>\n\n/* f() {\n */\nint f(int a);\nint f(int a)\n{\n"          \
  "  if (a) { assert(a); }\n  return a; // assert(0)\n}\n"                     \
  "struct s { int x; };\nvoid g(void) { assert(1), assert(\"(\"); }\n"

// Too large for the stack.
static book_t book;
static page_t page;

/**
 * @brief Every number of one file is exact
 *
 * @param none
 * @return none
 */
static void test_file(void) {
  char text[] = SOURCE, last[] = "int a;\nint b;";
  const count_t want = {{1, 12, 8, 2, 1, 3}};
  count_t c = count_file("a/tests/f_test.c", text);
  assert(memcmp(&c, &want, sizeof(c)) == 0);
  c = count_file("a/src/f.c", last);
  assert(c.n[N_LINES] == 2 && c.n[N_CODE] == 2 && c.n[N_TESTS] == 0);
}

/**
 * @brief Write a file into a folder of the test
 *
 * @param path path below build/book
 * @param text content
 * @return none
 */
static void put(const char *path, const char *text) {
  char full[128];
  snprintf(full, sizeof(full), "build/book/%s", path);
  char folder[128];
  snprintf(folder, sizeof(folder), "%s", GetDirectoryPath(full));
  assert(DirectoryExists(folder) || MakeDirectory(folder) == 0);
  assert(SaveFileText(full, text));
}

/**
 * @brief Make three lessons; the first two hold a game with an equal file
 *
 * @param none
 * @return none
 */
static void make_book(void) {
  put(CHAPTER("0x00-a"), "# A\n"), put(CHAPTER("0x01-b"), "# B\n");
  put("0x00-a/src/game.c", "int a;\n"), put("0x00-a/src/level.c", "int l;\n");
  put("0x01-b/src/game.c", "int b;\n"), put("0x01-b/src/level.c", "int l;\n");
  put(CHAPTER("0x02-c"), "# C\n"), put("0x02-c/src/game.c", "int c;\n");
  put("0x03-d/src/x.c", "int x;\n"), put("0x01-b/build/y.c", "int y;\n");
}

/**
 * @brief Equal files count once, and the last whole game is found
 *
 * @param none
 * @return none
 */
static void test_book(void) {
  assert(book_read(&book, "build/book") == 3 && book.game == 1);
  assert(book.all.n[N_FILES] == 6 && book.once.n[N_FILES] == 5);
  assert(book.play.n[N_FILES] == 2 && book.play.n[N_LINES] == 2);
  book_write(&book, &page);
  assert(strstr(page.text, "3 lessons; the last game is in 0x01.") != NULL);
  assert(strstr(page.text, "| C files | 6 | 5 | 2 |\n") != NULL);
}

int main(void) {
  SetTraceLogLevel(LOG_NONE);
  test_file();
  make_book(), test_book();
  assert(book_run("build/nothing", NULL) == 1);
  printf("count: file, book: ok\n");
  return 0;
}
