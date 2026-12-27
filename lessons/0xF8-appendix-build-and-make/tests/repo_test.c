/**
 * @file repo_test.c
 * @brief Tests the walk through the lessons and the page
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

#include "page.h"
#include "raylib.h"
#include "repo.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

// Small book made by this test.
#define BOOK "build/book"
// Document for the page test.
#define DOC "build/doc.md"

// Names of the visited files, one after the other.
static char seen[256];
// Pages are too large for the stack.
static page_t page;

/**
 * @brief Make a folder and one file in it
 *
 * @param folder folder in the book
 * @param name file name
 * @return none
 */
static void make_file(const char *folder, const char *name) {
  MakeDirectory(TextFormat("%s/%s", BOOK, folder));
  char text[] = "text";
  assert(SaveFileText(TextFormat("%s/%s/%s", BOOK, folder, name), text));
}

/**
 * @brief Remember the name of a visited file
 *
 * @param user expected value of the user pointer
 * @param path file path
 * @param text file content
 * @return none
 */
static void note(void *user, const char *path, const char *text) {
  assert(user == seen && strcmp(text, "text") == 0);
  strncat(seen, GetFileName(path), 32), strncat(seen, " ", 2);
}

/**
 * @brief Only names like 0xNN-title are lessons
 *
 * @param none
 * @return none
 */
static void test_number(void) {
  assert(lesson_number("0xF8-appendix") == 248);
  assert(lesson_number("0x00-hello-window") == 0);
  assert(lesson_number("0xF8") < 0 && lesson_number("0xG8-a") < 0);
  assert(lesson_number("scripts") < 0 && lesson_number("") < 0);
}

/**
 * @brief A text is cut into lines, empty ones included
 *
 * @param none
 * @return none
 */
static void test_lines(void) {
  char text[] = "one\n\nlast", *at = text;
  assert(strcmp(text_next_line(&at), "one") == 0);
  assert(text_next_line(&at)[0] == '\0');
  assert(strcmp(text_next_line(&at), "last") == 0);
  assert(text_next_line(&at) == NULL && text_next_line(&at) == NULL);
}

/**
 * @brief Make two lessons and a folder that is none
 *
 * @param none
 * @return none
 */
static void make_book(void) {
  make_file("0x0B-two/src", "b.c"), make_file("0x0B-two/src", "a.h");
  make_file("0x0B-two/build", "no.c"), make_file("0x0A-one", "README.md");
  make_file("notes", "x.c");
}

/**
 * @brief Lessons and files come in order, and products are skipped
 *
 * @param none
 * @return none
 */
static void test_walk(void) {
  static repo_t r;
  assert(repo_open(&r, BOOK) == 2 && r.at[0].number == 10);
  assert(lesson_visit(&r.at[1], ".c;.h", note, seen) == 2);
  assert(strcmp(seen, "a.h b.c ") == 0 && !lesson_text(&r.at[1], "README.md"));
  assert(!lesson_chapter(&r.at[0]));
}

/**
 * @brief A page replaces the text between its markers and nothing else
 *
 * @param none
 * @return none
 */
static void test_page(void) {
  char doc[] = "a\n<!-- begin t -->\nold\n<!-- end t -->\nz\n";
  assert(SaveFileText(DOC, doc)), page_add(&page, "new %d\n", 7);
  assert(page_splice(&page, DOC, "t") && page_splice(&page, DOC, "t"));
  assert(!page_splice(&page, DOC, "u") && !page_splice(&page, "no.md", "t"));
  char *now = LoadFileText(DOC);
  assert(!strcmp(now, "a\n<!-- begin t -->\nnew 7\n<!-- end t -->\nz\n"));
}

int main(void) {
  SetTraceLogLevel(LOG_NONE);
  test_number(), test_lines();
  make_book(), test_walk();
  test_page();
  printf("repo: numbers, lines, walk, page: ok\n");
  return 0;
}
