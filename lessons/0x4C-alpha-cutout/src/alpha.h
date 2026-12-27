/**
 * @file alpha.h
 * @brief Header for alpha testing and dithering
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

#ifndef ALPHA_H
#define ALPHA_H

#include <stdbool.h>

/**
 * @brief How a fragment with alpha is treated
 */
typedef enum {
  ALPHA_BLEND,  // Mixed with the destination.
  ALPHA_CUTOUT, // Kept or discarded whole.
  ALPHA_DITHER, // Kept or discarded by a pattern.
  ALPHA_MODES,  // Number of modes.
} alpha_mode_t;

/**
 * @brief Whether a fragment survives an alpha test
 *
 * @param a alpha 0..255
 * @param threshold minimum alpha, inclusive
 * @return true when a is at least the threshold
 */
bool alpha_pass(unsigned char a, unsigned char threshold);

/**
 * @brief One entry of the 4x4 Bayer matrix
 *
 * @param x column, any integer
 * @param y row, any integer
 * @return value 0..15
 */
int bayer4(int x, int y);

/**
 * @brief Whether a fragment survives ordered dithering
 *
 * Keeps a fragment when its alpha beats the Bayer threshold at its position,
 * so average coverage matches alpha.
 *
 * @param a alpha 0..255
 * @param x column
 * @param y row
 * @return true when kept
 */
bool dither_keep(unsigned char a, int x, int y);

/**
 * @brief Display name of a mode
 *
 * @param m mode
 * @return name, or "?" when out of range
 */
const char *alpha_name(alpha_mode_t m);

#endif // ALPHA_H
