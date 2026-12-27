/**
 * @file repo.h
 * @brief Header for walking through the lessons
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

#ifndef REPO_H
#define REPO_H

// Most lessons a book can have: 0x00 to 0xFF.
#define LESSON_MAX 256
// Longest path in bytes.
#define PATH_LEN 512

/**
 * @brief One lesson folder
 */
typedef struct {
  int number;          // 0 to 255, from the folder name.
  char path[PATH_LEN]; // Path of the folder.
} lesson_t;

/**
 * @brief Every lesson folder, sorted by number
 */
typedef struct {
  lesson_t at[LESSON_MAX]; // The lessons.
  int count;               // How many there are.
} repo_t;

/**
 * @brief A function that receives one file
 */
typedef void (*visit_fn)(void *user, const char *path, const char *text);

/**
 * @brief Number of a lesson folder
 *
 * @param name folder name, such as 0xF8-appendix-build-and-make
 * @return 0 to 255, or -1 when the name is not a lesson
 */
int lesson_number(const char *name);

/**
 * @brief Find every lesson folder
 *
 * @param r receives the lessons
 * @param folder folder that holds them, such as ..
 * @return number of lessons
 */
int repo_open(repo_t *r, const char *folder);

/**
 * @brief Read one file of a lesson
 *
 * @param l lesson
 * @param name file name, such as Makefile
 * @return text to free with UnloadFileText, or NULL when there is no such file
 */
char *lesson_text(const lesson_t *l, const char *name);

/**
 * @brief Read the chapter of a lesson
 *
 * The chapters are in CHAPTERS, next to the folder of the lessons.
 *
 * @param l lesson
 * @return text to free with UnloadFileText, or NULL when there is no chapter
 */
char *lesson_chapter(const lesson_t *l);

/**
 * @brief Hand every file of some ends to a function, sorted by path
 *
 * Files in a build folder are skipped: they are products, not sources.
 *
 * @param l lesson
 * @param ends file endings, such as ".c;.h"
 * @param fn function to call
 * @param user value passed on to fn
 * @return number of files
 */
int lesson_visit(const lesson_t *l, const char *ends, visit_fn fn, void *user);

/**
 * @brief Cut the next line out of a text
 *
 * @param text place in the text, moved to the line after
 * @return line without its end, or NULL at the end of the text
 */
char *text_next_line(char **text);

#endif // REPO_H
