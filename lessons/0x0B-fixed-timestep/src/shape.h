/**
 * @file shape.h
 * @brief Header for square and HUD drawing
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

#ifndef SHAPE_H
#define SHAPE_H

#include "raylib.h"

/**
 * @brief Draw the moving square
 *
 * @param x center in screen pixels
 * @param y center in screen pixels
 * @param size side in pixels
 * @param color fill color
 * @return none
 */
void shape_square(float x, float y, float size, Color color);

/**
 * @brief Draw the tick counter, the interpolation alpha and the key hints
 *
 * @param ticks simulation steps run
 * @param alpha interpolation fraction
 * @param y top of the HUD lines in screen pixels
 * @return none
 */
void shape_hud(int ticks, float alpha, int y);

#endif // SHAPE_H
