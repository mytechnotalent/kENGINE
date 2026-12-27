/**
 * @file maze.c
 * @brief The demo maze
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

#include "maze.h"

// '#' is a wall, '.' is floor.
static const char *const ROWS[MAZE_H_CELLS] = {
    "##########", "#........#", "#.####.#.#", "#.#....#.#", "#.#.##.#.#",
    "#.#..#.#.#", "#.####...#", "#........#", "##########"};

const grid_t MAZE = {MAZE_W, MAZE_H_CELLS, ROWS};

bool maze_open(cell_t c) {
  if (c.x < 0 || c.y < 0 || c.x >= MAZE_W || c.y >= MAZE_H_CELLS)
    return false;
  return ROWS[c.y][c.x] != '#';
}
