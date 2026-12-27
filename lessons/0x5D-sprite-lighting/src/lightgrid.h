/**
 * @file lightgrid.h
 * @brief Header for the light grid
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

#ifndef LIGHTGRID_H
#define LIGHTGRID_H

#include "raylib.h"

/**
 * @brief Light level per grid cell
 */
typedef struct {
  int width, height;           // Grid size.
  const unsigned char *levels; // Row-major 0..255.
} lightgrid_t;

/**
 * @brief Level of one cell, clamping the coordinates
 *
 * @param g grid
 * @param x column
 * @param y row
 * @return level
 */
unsigned char light_cell(const lightgrid_t *g, int x, int y);

/**
 * @brief Interpolated level at a continuous position
 *
 * Cell centers sit at integer + 0.5.
 *
 * @param g grid
 * @param p position in cell units
 * @return level 0..255
 */
float light_bilinear(const lightgrid_t *g, Vector2 p);

/**
 * @brief Tint a sprite color by a light level
 *
 * @param base sprite color
 * @param level light 0..255
 * @return scaled color, alpha unchanged
 */
Color light_tint(Color base, float level);

#endif // LIGHTGRID_H
