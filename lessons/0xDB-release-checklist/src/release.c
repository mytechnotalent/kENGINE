/**
 * @file release.c
 * @brief Release checklist that a program checks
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

#include "release.h"
#include "qa.h"
#include "raylib.h"
#include <stdio.h>
#include <string.h>

// Largest total size of the assets in bytes: two megabytes.
#define ASSETS_MAX (2L * 1024 * 1024)

/**
 * @brief A question about one file
 */
typedef bool (*file_fn)(const char *path);

// Names of files that the game writes while somebody plays.
static const char *const LEFTOVERS[] = {"settings.cfg", "keys.cfg", "slot1.sav",
                                        "slot2.sav", "slot3.sav"};
#define LEFTOVER_COUNT ((int)(sizeof(LEFTOVERS) / sizeof(LEFTOVERS[0])))
// Words that must not be in a finished source file. They are cut in two here,
// so that this file does not report itself.
static const char *const MARKS[] = {"TO"
                                    "DO",
                                    "FIX"
                                    "ME",
                                    "/Us"
                                    "ers/",
                                    "/ho"
                                    "me/",
                                    "C:"
                                    "\\\\"};
#define MARK_COUNT ((int)(sizeof(MARKS) / sizeof(MARKS[0])))

/**
 * @brief Whether every line of the quality checklist passes
 *
 * @param folder unused, the quality checklist runs where the program runs
 * @param note receives the number of lines, or the first failure
 * @return true when all pass
 */
static bool check_quality(const char *folder, char *note) {
  char why[QA_NOTE];
  (void)folder;
  for (int i = 0; i < qa_count(); ++i)
    if (!qa_check(qa_item(i), why))
      return snprintf(note, RELEASE_NOTE, "%s", qa_item(i)->name), false;
  return snprintf(note, RELEASE_NOTE, "%d lines", qa_count()), true;
}

/**
 * @brief Find the first file that gives a bad answer
 *
 * @param list files
 * @param ask question
 * @return its place in the list, list->count when all are good
 */
static unsigned first_bad(const FilePathList *list, file_fn ask) {
  unsigned i = 0;
  while (i < list->count && ask(list->paths[i]))
    ++i;
  return i;
}

/**
 * @brief Ask a question about every file of some kinds in a folder
 *
 * @param folder folder, searched with everything inside it
 * @param kinds endings such as ".c;.h"
 * @param ask question
 * @param note receives the number of files, or the first bad one
 * @return true when there are files and all are good
 */
static bool all_files(const char *folder, const char *kinds, file_fn ask,
                      char *note) {
  FilePathList list = LoadDirectoryFilesEx(folder, kinds, true);
  unsigned n = list.count, bad = first_bad(&list, ask);
  bad < n ? snprintf(note, RELEASE_NOTE, "%s", list.paths[bad])
          : snprintf(note, RELEASE_NOTE, "%u files", n);
  return UnloadDirectoryFiles(list), n > 0 && bad == n;
}

/**
 * @brief Whether a file begins with some bytes
 *
 * @param path file
 * @param magic bytes that every file of this kind begins with
 * @param size number of bytes, at most 8
 * @return true when they are there
 */
static bool begins(const char *path, const char *magic, size_t size) {
  char head[8] = {0};
  FILE *f = fopen(path, "rb");
  if (f == NULL)
    return false;
  size_t n = fread(head, 1, size, f);
  return fclose(f) == 0 && n == size && memcmp(head, magic, size) == 0;
}

/**
 * @brief Whether a file is a PNG picture
 *
 * @param path file
 * @return true when it begins like one
 */
static bool is_png(const char *path) { return begins(path, "\x89PNG\r\n", 6); }

/**
 * @brief Whether a file is an OGG sound
 *
 * @param path file
 * @return true when it begins like one
 */
static bool is_ogg(const char *path) { return begins(path, "OggS", 4); }

/**
 * @brief Whether a text file contains some text
 *
 * @param path file
 * @param text text to look for
 * @return true when it is there
 */
static bool contains(const char *path, const char *text) {
  char *all = LoadFileText(path);
  bool found = all != NULL && strstr(all, text) != NULL;
  UnloadFileText(all);
  return found;
}

/**
 * @brief Whether a source file names its license
 *
 * @param path file
 * @return true when it does
 */
static bool is_licensed(const char *path) {
  return contains(path, "MIT License") && contains(path, "Copyright (c)");
}

/**
 * @brief Whether a source file has no open work and no path of one computer
 *
 * @param path file
 * @return false when one of the marks is in it
 */
static bool is_finished(const char *path) {
  for (int i = 0; i < MARK_COUNT; ++i)
    if (contains(path, MARKS[i]))
      return false;
  return true;
}

/**
 * @brief Whether every picture is a PNG file
 *
 * @param folder lesson folder
 * @param note receives the result
 * @return true when all are
 */
static bool check_pictures(const char *folder, char *note) {
  return all_files(TextFormat("%s/assets", folder), ".png", is_png, note);
}

/**
 * @brief Whether every sound is an OGG file
 *
 * @param folder lesson folder
 * @param note receives the result
 * @return true when all are
 */
static bool check_sounds(const char *folder, char *note) {
  return all_files(TextFormat("%s/assets", folder), ".ogg", is_ogg, note);
}

/**
 * @brief Whether every source file names its license
 *
 * @param folder lesson folder
 * @param note receives the result
 * @return true when all do
 */
static bool check_license(const char *folder, char *note) {
  return all_files(TextFormat("%s/src", folder), ".c;.h", is_licensed, note);
}

/**
 * @brief Whether no source file is unfinished
 *
 * @param folder lesson folder
 * @param note receives the result
 * @return true when all are finished
 */
static bool check_finished(const char *folder, char *note) {
  return all_files(TextFormat("%s/src", folder), ".c;.h", is_finished, note);
}

/**
 * @brief Add up the size of every file in a list
 *
 * @param list files
 * @return bytes
 */
static long total_size(const FilePathList *list) {
  long size = 0;
  for (unsigned i = 0; i < list->count; ++i)
    size += DirectoryExists(list->paths[i]) ? 0 : GetFileLength(list->paths[i]);
  return size;
}

/**
 * @brief Whether the assets are small enough to download quickly
 *
 * @param folder lesson folder
 * @param note receives the size
 * @return true below ASSETS_MAX
 */
static bool check_size(const char *folder, char *note) {
  const char *assets = TextFormat("%s/assets", folder);
  FilePathList list = LoadDirectoryFilesEx(assets, NULL, true);
  long size = total_size(&list);
  snprintf(note, RELEASE_NOTE, "%ld of %ld bytes", size, ASSETS_MAX);
  return UnloadDirectoryFiles(list), size > 0 && size <= ASSETS_MAX;
}

/**
 * @brief Whether nobody's options, keys and saves are in the folder
 *
 * @param folder lesson folder
 * @param note receives the last file that must go
 * @return true when none is there
 */
static bool check_leftovers(const char *folder, char *note) {
  int found = 0;
  snprintf(note, RELEASE_NOTE, "none found");
  for (int i = 0; i < LEFTOVER_COUNT; ++i)
    if (FileExists(TextFormat("%s/%s", folder, LEFTOVERS[i])))
      snprintf(note, RELEASE_NOTE, "%s", LEFTOVERS[i]), ++found;
  return found == 0;
}

// The checklist.
static const release_item_t ITEMS[] = {
    {"the quality checklist passes", check_quality},
    {"every picture is a PNG file", check_pictures},
    {"every sound is an OGG file", check_sounds},
    {"the assets are below 2 MB", check_size},
    {"no options or saves are left", check_leftovers},
    {"every source has its license", check_license},
    {"no source is unfinished", check_finished},
    {"play from the title to the end", NULL},
    {"listen to every sound", NULL},
    {"start it on a second computer", NULL}};

int release_count(void) { return (int)(sizeof(ITEMS) / sizeof(ITEMS[0])); }

const release_item_t *release_item(int i) { return &ITEMS[i]; }
