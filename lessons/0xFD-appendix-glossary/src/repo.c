/**
 * @file repo.c
 * @brief Finds the lesson folders and reads their files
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

#include "repo.h"
#include "raylib.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int lesson_number(const char *name) {
  bool shaped = strncmp(name, "0x", 2) == 0 && isxdigit((unsigned char)name[2]);
  if (!shaped || !isxdigit((unsigned char)name[3]) || name[4] != '-')
    return -1;
  return (int)strtol(name, NULL, 16);
}

/**
 * @brief Add a folder when its name is a lesson
 *
 * @param r lessons
 * @param path path of the folder
 * @return none
 */
static void add_lesson(repo_t *r, const char *path) {
  int number = lesson_number(GetFileName(path));
  if (number < 0 || r->count >= LESSON_MAX || !DirectoryExists(path))
    return;
  lesson_t *l = &r->at[r->count++];
  l->number = number;
  snprintf(l->path, sizeof(l->path), "%s", path);
}

/**
 * @brief Order two lessons for qsort
 *
 * @param a first lesson
 * @param b second lesson
 * @return negative, zero or positive
 */
static int by_number(const void *a, const void *b) {
  return ((const lesson_t *)a)->number - ((const lesson_t *)b)->number;
}

int repo_open(repo_t *r, const char *folder) {
  FilePathList list = LoadDirectoryFiles(folder);
  r->count = 0;
  for (unsigned int i = 0; i < list.count; ++i)
    add_lesson(r, list.paths[i]);
  UnloadDirectoryFiles(list);
  return qsort(r->at, (size_t)r->count, sizeof(r->at[0]), by_number), r->count;
}

char *lesson_text(const lesson_t *l, const char *name) {
  char path[PATH_LEN + 64];
  snprintf(path, sizeof(path), "%s/%s", l->path, name);
  return FileExists(path) ? LoadFileText(path) : NULL;
}

char *lesson_chapter(const lesson_t *l) {
  char path[PATH_LEN * 2];
  snprintf(path, sizeof(path), "%s/../CHAPTERS/chapter-%s.md",
           GetDirectoryPath(l->path), GetFileName(l->path));
  return FileExists(path) ? LoadFileText(path) : NULL;
}

/**
 * @brief Order two paths for qsort
 *
 * @param a pointer to the first path
 * @param b pointer to the second path
 * @return negative, zero or positive
 */
static int by_path(const void *a, const void *b) {
  return strcmp(*(char *const *)a, *(char *const *)b);
}

/**
 * @brief Hand one file to a function
 *
 * @param path file path
 * @param fn function to call
 * @param user value passed on to fn
 * @return 1, or 0 for a product or an unreadable file
 */
static int visit_file(const char *path, visit_fn fn, void *user) {
  char *text = strstr(path, "/build/") ? NULL : LoadFileText(path);
  if (text == NULL)
    return 0;
  fn(user, path, text);
  UnloadFileText(text);
  return 1;
}

int lesson_visit(const lesson_t *l, const char *ends, visit_fn fn, void *user) {
  FilePathList list = LoadDirectoryFilesEx(l->path, ends, true);
  int n = 0;
  qsort(list.paths, list.count, sizeof(list.paths[0]), by_path);
  for (unsigned int i = 0; i < list.count; ++i)
    n += visit_file(list.paths[i], fn, user);
  return UnloadDirectoryFiles(list), n;
}

char *text_next_line(char **text) {
  char *line = *text;
  size_t n = strcspn(line, "\n");
  if (line[0] == '\0')
    return NULL;
  *text = line[n] == '\n' ? line + n + 1 : line + n;
  return line[n] = '\0', line;
}
