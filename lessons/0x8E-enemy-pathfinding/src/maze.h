/**
 * @file maze.h
 * @brief Header for the demo maze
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

#ifndef MAZE_H
#define MAZE_H

#include "path.h"
#include <stdbool.h>

// Maze size in cells.
#define MAZE_W 10
#define MAZE_H_CELLS 9
// Where the player and the enemy start.
#define MAZE_PLAYER ((cell_t){1, 1})
#define MAZE_ENEMY ((cell_t){8, 7})

/**
 * @brief The maze as a grid for path_field
 */
extern const grid_t MAZE;

/**
 * @brief Whether a cell can be entered
 *
 * @param c cell
 * @return true when inside and not a wall
 */
bool maze_open(cell_t c);

#endif // MAZE_H
