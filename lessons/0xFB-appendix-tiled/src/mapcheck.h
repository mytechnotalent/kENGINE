/**
 * @file mapcheck.h
 * @brief Header for checking a Tiled map against the rules of the game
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

#ifndef MAPCHECK_H
#define MAPCHECK_H

#include "level.h"
#include <stdbool.h>

// Most problems kept for one map.
#define PROBLEM_MAX 32
// Longest problem text in bytes.
#define PROBLEM_LEN 96

/**
 * @brief Problems found in one map
 */
typedef struct {
  char text[PROBLEM_MAX][PROBLEM_LEN]; // One line per problem.
  int count;                           // Problems found, also those not kept.
} problems_t;

/**
 * @brief Check everything the loader does not check
 *
 * @param p problems, replaced
 * @param l level that was loaded without an error
 * @return true when no problem was found
 */
bool map_check(problems_t *p, const level_t *l);

/**
 * @brief Load a map, check it and print the result
 *
 * @param path map file
 * @return true when the map can be played
 */
bool map_file(const char *path);

#endif // MAPCHECK_H
