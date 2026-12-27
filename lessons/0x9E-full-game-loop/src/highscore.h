/**
 * @file highscore.h
 * @brief Header for a high-score table
 * @author Kevin Thomas
 * @date 2026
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
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER
 * DEALINGS IN THE SOFTWARE.
 */

#ifndef HIGHSCORE_H
#define HIGHSCORE_H

#include <stdbool.h>

// Maximum number of entries.
#define HIGHSCORE_MAX 5
// Maximum name length.
#define HIGHSCORE_NAME 4

/**
 * @brief A high-score table
 */
typedef struct {
  char names[HIGHSCORE_MAX][HIGHSCORE_NAME]; // Names.
  int scores[HIGHSCORE_MAX];                 // Scores.
  int count;                                 // Number of entries.
} highscores_t;

/**
 * @brief Start with an empty table
 *
 * @param h table
 * @return none
 */
void highscore_init(highscores_t *h);

/**
 * @brief Add an entry if it makes the table
 *
 * @param h table
 * @param name name
 * @param score score
 * @return true when added
 */
bool highscore_add(highscores_t *h, const char *name, int score);

/**
 * @brief Number of entries
 *
 * @param h table
 * @return count
 */
int highscore_count(const highscores_t *h);

/**
 * @brief Name at an index
 *
 * @param h table
 * @param i index
 * @return name
 */
const char *highscore_name(const highscores_t *h, int i);

/**
 * @brief Score at an index
 *
 * @param h table
 * @param i index
 * @return score
 */
int highscore_score(const highscores_t *h, int i);

#endif // HIGHSCORE_H
