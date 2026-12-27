/**
 * @file life.h
 * @brief Header for death and restart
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

#ifndef LIFE_H
#define LIFE_H

#include <stdbool.h>

// Maximum number of lives.
#define LIVES_MAX 9

/**
 * @brief The life counter and game-over flag
 */
typedef struct {
  int lives; // Lives left.
  bool over; // Game over.
} life_t;

/**
 * @brief Start with the given lives
 *
 * @param l life
 * @param lives starting lives
 * @return none
 */
void life_init(life_t *l, int lives);

/**
 * @brief Lose a life, setting game over at zero
 *
 * @param l life
 * @return true when a life was lost
 */
bool life_lose(life_t *l);

/**
 * @brief Whether the game is over
 *
 * @param l life
 * @return true at zero lives
 */
bool life_over(const life_t *l);

/**
 * @brief Reset to the starting lives
 *
 * @param l life
 * @param lives starting lives
 * @return none
 */
void life_reset(life_t *l, int lives);

/**
 * @brief Lives left
 *
 * @param l life
 * @return count
 */
int life_count(const life_t *l);

#endif // LIFE_H
