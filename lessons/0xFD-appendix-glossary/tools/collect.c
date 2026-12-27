/**
 * @file collect.c
 * @brief Adds the new words of every lesson to the glossary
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

#include "chapter.h"
#include "raylib.h"
#include "repo.h"
#include <stdio.h>

// The lessons, the words before and now, and the text made from them.
static repo_t repo;
static glossary_t old, words;
static page_t page;

/**
 * @brief Read the words that are in the glossary already
 *
 * @param path glossary file
 * @return none
 */
static void read_glossary(const char *path) {
  char *text = LoadFileText(path);
  if (text != NULL)
    glossary_parse(&old, text);
  UnloadFileText(text);
}

/**
 * @brief Read the new words of one lesson
 *
 * @param l lesson
 * @return number of words the lesson defines
 */
static int read_lesson(const lesson_t *l) {
  char link[LINK_LEN], *text = lesson_chapter(l);
  snprintf(link, sizeof(link), "[0x%02X](../../CHAPTERS/chapter-%s.md)",
           (unsigned)l->number, GetFileName(l->path));
  int n = text != NULL ? chapter_words(&words, text, link) : 0;
  return UnloadFileText(text), n;
}

/**
 * @brief Print the words of one glossary that another one does not have
 *
 * @param a glossary
 * @param b the other one
 * @param what text before each word
 * @return none
 */
static void print_missing(const glossary_t *a, const glossary_t *b,
                          const char *what) {
  for (int i = 0; i < a->count; ++i)
    if (glossary_find(b, a->rows[i].word) < 0)
      printf("  %s: %s\n", what, a->rows[i].word);
}

/**
 * @brief Print what changed and take over the edited meanings
 *
 * @param lessons number of lessons
 * @param rows number of words they define
 * @return none
 */
static void compare(int lessons, int rows) {
  print_missing(&words, &old, "new"), print_missing(&old, &words, "gone");
  int kept = glossary_keep(&words, &old);
  printf("%d lessons, %d rows, %d words, %d new, %d gone\n", lessons, rows,
         words.count, words.count - kept, old.count - kept);
}

/**
 * @brief Read every lesson and report the numbers
 *
 * @param folder folder with the lessons
 * @return none
 */
static void read_book(const char *folder) {
  int rows = 0, count = repo_open(&repo, folder);
  for (int i = 0; i < count; ++i)
    rows += read_lesson(&repo.at[i]);
  compare(count, rows);
}

int main(int argc, char **argv) {
  SetTraceLogLevel(LOG_NONE);
  read_glossary("glossary.md"), read_book(argc > 1 ? argv[1] : "..");
  glossary_write(&words, &page);
  if (words.count > 0 && page_splice(&page, "glossary.md", "words"))
    return 0;
  return printf("could not write glossary.md\n"), 1;
}
