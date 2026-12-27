/**
 * @file layout.h
 * @brief Header for fitting rectangles inside a window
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

#ifndef LAYOUT_H
#define LAYOUT_H

#include "raylib.h"

/**
 * @brief Largest centered rectangle with the source aspect ratio
 *
 * @param sw source width
 * @param sh source height
 * @param dw destination width
 * @param dh destination height
 * @return fitted rectangle, zero when any size is not positive
 */
Rectangle layout_fit(int sw, int sh, int dw, int dh);

/**
 * @brief Same as fit but shrunk to a whole-number scale
 *
 * @param sw source width
 * @param sh source height
 * @param dw destination width
 * @param dh destination height
 * @return integer-scaled rectangle, zero when nothing fits
 */
Rectangle layout_integer(int sw, int sh, int dw, int dh);

#endif // LAYOUT_H
