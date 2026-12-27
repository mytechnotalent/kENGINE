/**
 * @file highscore.c
 * @brief A high-score table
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

#include "highscore.h"
#include <stdio.h>
#include <string.h>

void highscore_init(highscores_t *h) { h->count = 0; }

/**
 * @brief Find the insert position
 *
 * @param h table
 * @param score score
 * @return index
 */
static int find_spot(const highscores_t *h, int score) {
  for (int i = 0; i < h->count; ++i)
    if (score > h->scores[i])
      return i;
  return h->count;
}

/**
 * @brief Insert an entry at an index
 *
 * @param h table
 * @param i index
 * @param name name
 * @param score score
 * @return none
 */
static void insert_at(highscores_t *h, int i, const char *name, int score) {
  h->scores[i] = score;
  snprintf(h->names[i], HIGHSCORE_NAME, "%s", name);
}

/**
 * @brief Insert an entry at a spot
 *
 * @param h table
 * @param spot index
 * @param name name
 * @param score score
 * @return none
 */
static void insert_entry(highscores_t *h, int spot, const char *name,
                         int score) {
  for (int i = h->count - 1; i > spot; --i) {
    h->scores[i] = h->scores[i - 1];
    strcpy(h->names[i], h->names[i - 1]);
  }
  insert_at(h, spot, name, score);
}

/**
 * @brief Make room for an entry
 *
 * @param h table
 * @return none
 */
static void make_room(highscores_t *h) {
  if (h->count < HIGHSCORE_MAX)
    h->count++;
}

bool highscore_add(highscores_t *h, const char *name, int score) {
  if (h->count == HIGHSCORE_MAX && score <= h->scores[HIGHSCORE_MAX - 1])
    return false;
  int spot = find_spot(h, score);
  make_room(h);
  insert_entry(h, spot, name, score);
  return true;
}

int highscore_count(const highscores_t *h) { return h->count; }

const char *highscore_name(const highscores_t *h, int i) {
  if (i < 0 || i >= h->count)
    return "";
  return h->names[i];
}

int highscore_score(const highscores_t *h, int i) {
  if (i < 0 || i >= h->count)
    return 0;
  return h->scores[i];
}
