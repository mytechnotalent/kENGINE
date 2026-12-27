/**
 * @file grid.h
 * @brief Header for the solid-cell grid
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
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS
 * IN THE SOFTWARE.
 */

#ifndef GRID_H
#define GRID_H

#include "raylib.h"
#include <stdbool.h>

/**
 * @brief A rectangular map of solid cells
 */
typedef struct {
  int width;               // Columns.
  int height;              // Rows.
  const char *const *rows; // Row strings, '#' is solid.
} grid_t;

/**
 * @brief Whether a cell is solid
 *
 * Outside the grid counts as solid, so nothing can leave the map.
 *
 * @param g grid
 * @param x column
 * @param y row
 * @return true when solid or outside
 */
bool grid_solid(const grid_t *g, int x, int y);

/**
 * @brief Whether a square overlaps a solid cell
 *
 * @param g grid
 * @param x center x in map units
 * @param y center y in map units
 * @param radius half the square side
 * @return true when any cell under the square is solid
 */
bool grid_blocked(const grid_t *g, float x, float y, float radius);

/**
 * @brief Move with axis-separated collision, sliding along walls
 *
 * @param g grid
 * @param pos start position
 * @param delta wanted movement
 * @param radius half the square side
 * @return position after the move
 */
Vector2 grid_move(const grid_t *g, Vector2 pos, Vector2 delta, float radius);

#endif // GRID_H
