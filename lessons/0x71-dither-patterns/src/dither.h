/**
 * @file dither.h
 * @brief Header for palette dithering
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

#ifndef DITHER_H
#define DITHER_H

#include "raylib.h"

// Maximum image side for error diffusion.
#define DITHER_MAX 64

/**
 * @brief Nearest palette color
 *
 * @param pal palette
 * @param n count
 * @param c color
 * @return closest entry
 */
Color quantize(const Color *pal, int n, Color c);

/**
 * @brief Strength of the ordered pattern that suits a palette
 *
 * The average distance from an entry to its nearest neighbor, measured in
 * levels per channel. Black and white give 255.
 *
 * @param pal palette
 * @param n entries
 * @return spread in color levels, 0 for fewer than two entries
 */
float dither_spread(const Color *pal, int n);

/**
 * @brief Nearest palette color biased by a Bayer offset
 *
 * @param pal palette
 * @param n count
 * @param c color
 * @param x column, selects the pattern cell
 * @param y row
 * @return chosen entry
 */
Color quantize_dither(const Color *pal, int n, Color c, int x, int y);

/**
 * @brief Quantize a whole image with Floyd-Steinberg error diffusion
 *
 * @param pal palette
 * @param n count
 * @param src source pixels, row-major
 * @param dst destination pixels, row-major
 * @param w width
 * @param h height, at most DITHER_MAX and w at most DITHER_MAX
 * @return none
 */
void diffuse(const Color *pal, int n, const Color *src, Color *dst, int w,
             int h);

#endif // DITHER_H
