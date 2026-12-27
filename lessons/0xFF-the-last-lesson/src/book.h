/**
 * @file book.h
 * @brief Header for counting a whole book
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

#ifndef BOOK_H
#define BOOK_H

#include "count.h"
#include "page.h"

/**
 * @brief Everything counted in a book
 */
typedef struct {
  int lessons;  // Lessons with a chapter.
  int game;     // Last lesson that holds the game, or -1.
  count_t all;  // Every file of every lesson.
  count_t once; // Files with the same text counted once.
  count_t part; // Files of the lesson being read.
  count_t play; // Files of the last game.
  seen_t seen;  // Files seen so far.
} book_t;

/**
 * @brief Count every lesson
 *
 * @param b book, all zeros at the start
 * @param folder folder with the lessons
 * @return number of lessons
 */
int book_read(book_t *b, const char *folder);

/**
 * @brief Write the numbers as a table
 *
 * @param b book
 * @param p page
 * @return none
 */
void book_write(const book_t *b, page_t *p);

/**
 * @brief Count a book and show the table
 *
 * @param folder folder with the lessons
 * @param document document to refresh, or NULL to print
 * @return 0 on success, 1 otherwise
 */
int book_run(const char *folder, const char *document);

#endif // BOOK_H
