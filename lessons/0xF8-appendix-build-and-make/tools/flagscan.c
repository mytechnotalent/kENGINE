/**
 * @file flagscan.c
 * @brief Lists every compiler flag and make target of the book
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

#include "flags.h"
#include "page.h"
#include "raylib.h"
#include "repo.h"
#include <stdio.h>

// Folder with the lessons when none is given.
#define FOLDER ".."

// The lessons, the counts and the text.
static repo_t repo;
static tally_t flags, targets;
static page_t page;

/**
 * @brief Count the flags and targets of one lesson
 *
 * @param l lesson
 * @return none
 */
static void scan(const lesson_t *l) {
  char *a = lesson_text(l, "Makefile"), *b = lesson_text(l, "Makefile");
  if (a != NULL)
    flags_scan(&flags, a, l->number);
  if (b != NULL)
    targets_scan(&targets, b, l->number);
  UnloadFileText(a), UnloadFileText(b);
}

/**
 * @brief Write one table row
 *
 * @param r counted name
 * @param e its explanation, or NULL
 * @return none
 */
static void row(const tally_row_t *r, const entry_t *e) {
  page_add(&page, "| `%s` | %d | `0x%02X` | %s |\n", r->name, r->lessons,
           r->first, e ? e->about : "NOT EXPLAINED");
}

/**
 * @brief Write one table
 *
 * @param title head of the first column
 * @param t tally
 * @param find function that explains a name
 * @return none
 */
static void table(const char *title, const tally_t *t,
                  const entry_t *(*find)(const char *)) {
  page_add(&page, "| %s | Lessons | First | What it does |\n", title);
  page_add(&page, "| --- | --- | --- | --- |\n");
  for (int i = 0; i < t->count; ++i)
    row(&t->rows[i], find(t->rows[i].name));
}

/**
 * @brief Count every lesson and write both tables
 *
 * @param folder folder with the lessons
 * @return none
 */
static void write_tables(const char *folder) {
  repo_open(&repo, folder);
  for (int i = 0; i < repo.count; ++i)
    scan(&repo.at[i]);
  table("Flag", &flags, flag_find), page_add(&page, "\n");
  table("Target", &targets, target_find);
}

int main(int argc, char **argv) {
  SetTraceLogLevel(LOG_WARNING);
  write_tables(argc > 1 ? argv[1] : FOLDER);
  return page_show(&page, argc > 2 ? argv[2] : NULL, "flags") ? 0 : 1;
}
