/**
 * @file result.h
 * @brief Header for victory and defeat results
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

#ifndef RESULT_H
#define RESULT_H

#include "gamestate.h"
#include <stdbool.h>

/**
 * @brief A finished run's result
 */
typedef struct {
  bool won;  // Won the run.
  int score; // Final score.
  int lives; // Lives left.
} result_t;

/**
 * @brief Build a result from a finished run
 *
 * @param g state
 * @return result
 */
result_t result_from(const gamestate_t *g);

/**
 * @brief Title for the result
 *
 * @param r result
 * @return title
 */
const char *result_title(result_t r);

/**
 * @brief Whether the run was won
 *
 * @param r result
 * @return true when won
 */
bool result_won(result_t r);

/**
 * @brief Final score
 *
 * @param r result
 * @return score
 */
int result_score(result_t r);

#endif // RESULT_H
