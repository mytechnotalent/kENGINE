/**
 * @file chase.h
 * @brief Header for following a distance field one cell at a time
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

#ifndef CHASE_H
#define CHASE_H

#include "path.h"
#include <stdbool.h>

/**
 * @brief Something that walks from cell to cell
 */
typedef struct {
  cell_t at;  // Current cell.
  float wait; // Seconds until the next step is allowed.
} walker_t;

/**
 * @brief Distance from a cell to the field's start
 *
 * @param f field
 * @param c cell
 * @return steps, -1 when solid, unreachable or outside
 */
int chase_dist(const field_t *f, cell_t c);

/**
 * @brief Next cell on a shortest way to the field's start
 *
 * @param f field
 * @param from current cell
 * @return neighbor one step closer, or the same cell when there is none
 */
cell_t chase_next(const field_t *f, cell_t from);

/**
 * @brief Count down a walker's wait
 *
 * @param w walker
 * @param dt seconds
 * @return none
 */
void walker_tick(walker_t *w, float dt);

/**
 * @brief Step to a cell when the wait is over
 *
 * @param w walker
 * @param to cell to enter
 * @param period seconds to wait after the step
 * @return true when the walker moved
 */
bool walker_step(walker_t *w, cell_t to, float period);

#endif // CHASE_H
