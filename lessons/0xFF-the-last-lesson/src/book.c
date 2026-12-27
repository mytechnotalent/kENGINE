/**
 * @file book.c
 * @brief Counts every lesson of a book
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
#include "repo.h"
#include <stdio.h>

// Every lesson folder.
static repo_t repo;

// Head of the table.
#define HEAD                                                                   \
  "| Counted | All lessons | Each file once | Last game |\n"                   \
  "| --- | --- | --- | --- |\n"

// Names of the numbers in the table, indexed by number_t.
static const char *const NAMES[N_KINDS] = {"C files",         "Lines",
                                           "Lines with code", "Functions",
                                           "Test programs",   "Checks"};

/**
 * @brief Count a text without changing it
 *
 * @param path file path
 * @param text content
 * @return numbers
 */
static count_t count_copy(const char *path, const char *text) {
  char *copy = MemAlloc(TextLength(text) + 1);
  TextCopy(copy, text);
  count_t c = count_file(path, copy);
  return MemFree(copy), c;
}

/**
 * @brief Count one visited file
 *
 * @param user book_t
 * @param path file path
 * @param text content
 * @return none
 */
static void visit(void *user, const char *path, const char *text) {
  book_t *b = user;
  count_t c = count_copy(path, text);
  count_add(&b->all, &c), count_add(&b->part, &c);
  if (seen_first(&b->seen, text))
    count_add(&b->once, &c);
}

/**
 * @brief Whether a lesson has a file
 *
 * @param l lesson
 * @param name file name
 * @return true when it exists
 */
static bool has(const lesson_t *l, const char *name) {
  return FileExists(TextFormat("%s/%s", l->path, name));
}

/**
 * @brief Count one lesson
 *
 * @param b book
 * @param l lesson
 * @return none
 */
static void read_lesson(book_t *b, const lesson_t *l) {
  b->part = (count_t){0};
  char *chapter = lesson_chapter(l);
  b->lessons += chapter != NULL, UnloadFileText(chapter);
  lesson_visit(l, ".c;.h", visit, b);
  if (has(l, "src/game.c") && has(l, "src/level.c"))
    b->game = l->number, b->play = b->part;
}

int book_read(book_t *b, const char *folder) {
  int n = repo_open(&repo, folder);
  b->game = -1;
  for (int i = 0; i < n; ++i)
    read_lesson(b, &repo.at[i]);
  return b->lessons;
}

/**
 * @brief Write one row of the table
 *
 * @param b book
 * @param p page
 * @param i kind of number
 * @return none
 */
static void write_row(const book_t *b, page_t *p, int i) {
  page_add(p, "| %s | %d | %d | %d |\n", NAMES[i], b->all.n[i], b->once.n[i],
           b->play.n[i]);
}

void book_write(const book_t *b, page_t *p) {
  page_add(p, "%d lessons; the last game is in 0x%02X.\n\n", b->lessons,
           (unsigned)b->game);
  page_add(p, "%s", HEAD);
  for (int i = 0; i < N_KINDS; ++i)
    write_row(b, p, i);
}

int book_run(const char *folder, const char *document) {
  static book_t book;
  static page_t page;
  SetTraceLogLevel(LOG_NONE);
  if (book_read(&book, folder) == 0)
    return printf("no lessons in %s\n", folder), 1;
  return book_write(&book, &page), !page_show(&page, document, "numbers");
}
