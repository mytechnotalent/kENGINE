/**
 * @file calls.c
 * @brief Finds out which lesson uses and explains which function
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

#include "calls.h"
#include "code.h"
#include "raylib.h"
#include "repo.h"
#include <stddef.h>

// Every lesson folder.
static repo_t repo;

/**
 * @brief Count one call
 *
 * @param u use
 * @param lesson lesson number
 * @return none
 */
static void count_call(use_t *u, int lesson) {
  if (u->lessons == 0)
    u->first = lesson;
  u->lessons += u->lessons == 0 || u->last != lesson;
  u->last = lesson;
}

void calls_code(calls_t *c, char *code, int lesson) {
  char word[WORD_LEN];
  bool call;
  code_blank(code);
  for (const char *at = code; next_word(&at, word, &call);)
    if (call && api_find(&c->api, word) >= 0)
      count_call(&c->uses[api_find(&c->api, word)], lesson);
}

/**
 * @brief Remember the first chapter that calls and names a function
 *
 * @param u use
 * @param lesson lesson number
 * @return none
 */
static void teach(use_t *u, int lesson) {
  if (u->told || u->lessons == 0 || u->last != lesson)
    return;
  u->told = true, u->teacher = lesson;
}

void calls_prose(calls_t *c, char *chapter, int lesson) {
  char word[WORD_LEN];
  bool call;
  prose_blank(chapter);
  for (const char *at = chapter; next_word(&at, word, &call);)
    if (api_find(&c->api, word) >= 0)
      teach(&c->uses[api_find(&c->api, word)], lesson);
}

/**
 * @brief A lesson being read
 */
typedef struct {
  calls_t *calls; // Where to count.
  int lesson;     // Lesson number.
} visit_t;

/**
 * @brief Count the calls of one visited file
 *
 * @param user visit_t
 * @param path file path, not needed
 * @param text content
 * @return none
 */
static void visit_code(void *user, const char *path, const char *text) {
  visit_t *v = user;
  (void)path;
  char *copy = MemAlloc(TextLength(text) + 1);
  TextCopy(copy, text);
  calls_code(v->calls, copy, v->lesson);
  MemFree(copy);
}

/**
 * @brief Read the sources and the chapter of one lesson
 *
 * @param c calls
 * @param l lesson
 * @return none
 */
static void read_lesson(calls_t *c, const lesson_t *l) {
  visit_t v = {c, l->number};
  lesson_visit(l, ".c;.h", visit_code, &v);
  char *chapter = lesson_chapter(l);
  if (chapter != NULL)
    calls_prose(c, chapter, l->number);
  UnloadFileText(chapter);
}

int calls_book(calls_t *c, const char *folder) {
  int n = repo_open(&repo, folder);
  for (int i = 0; i < n; ++i)
    read_lesson(c, &repo.at[i]);
  return n;
}

/**
 * @brief Write one table row
 *
 * @param p page
 * @param f function
 * @param u its use
 * @return none
 */
static void write_row(page_t *p, const api_row_t *f, const use_t *u) {
  page_add(p, "| `%s` | %s | `0x%02X` | %d |\n", f->signature, f->about,
           (unsigned)(u->told ? u->teacher : u->first), u->lessons);
}

/**
 * @brief Write the title of a group and the head of its table
 *
 * @param p page
 * @param title title, or NULL when it stands there already
 * @return none
 */
static void write_head(page_t *p, const char *title) {
  if (title == NULL)
    return;
  page_add(p, "%s### %s\n\n", p->length ? "\n" : "", title);
  page_add(p, "| Function | What its author says | Lesson | Used in |\n");
  page_add(p, "| --- | --- | --- | --- |\n");
}

/**
 * @brief Write one group, when any of its functions is used
 *
 * @param c calls
 * @param p page
 * @param group index of the group
 * @return number of functions written
 */
static int write_group(const calls_t *c, page_t *p, int group) {
  int n = 0;
  for (int i = 0; i < c->api.count; ++i)
    if (c->api.rows[i].group == group && c->uses[i].lessons > 0)
      write_head(p, n++ == 0 ? c->api.groups[group] : NULL),
          write_row(p, &c->api.rows[i], &c->uses[i]);
  return n;
}

int calls_write(const calls_t *c, page_t *p) {
  int n = 0;
  for (int group = 0; group < c->api.group_count; ++group)
    n += write_group(c, p, group);
  return n;
}
