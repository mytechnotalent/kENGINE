/**
 * @file fit.h
 * @brief Header for integer scaling and snapping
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

#ifndef FIT_H
#define FIT_H

#include "raylib.h"

/**
 * @brief Integer-scaled placement of a source in a destination
 */
typedef struct {
  int scale; // Whole-number scale.
  int w, h;  // Scaled size.
  int x, y;  // Top-left, centered.
} fit_t;

/**
 * @brief Largest integer scale that fits, centered
 *
 * At least 1 even when the source is larger than the destination, in which
 * case the rectangle overflows and is centered.
 *
 * @param src_w source width
 * @param src_h source height
 * @param dst_w destination width
 * @param dst_h destination height
 * @return placement
 */
fit_t fit_integer(int src_w, int src_h, int dst_w, int dst_h);

/**
 * @brief Snap a position to the art-pixel grid
 *
 * @param p position
 * @param scale screen pixels per art pixel
 * @return snapped position
 */
Vector2 snap_to_grid(Vector2 p, float scale);

#endif // FIT_H
