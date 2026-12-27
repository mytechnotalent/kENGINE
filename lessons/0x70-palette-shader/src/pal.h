/**
 * @file pal.h
 * @brief Header for the palette texture data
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

#ifndef PAL_H
#define PAL_H

#include "raylib.h"

// Base colors and shades per color.
#define PAL_BASE 16
#define PAL_SHADES 16
// Total palette entries.
#define PAL_SIZE (PAL_BASE * PAL_SHADES)

/**
 * @brief Build an RGBA palette of shaded base colors
 *
 * Entry i * PAL_SHADES + k is base color i at shade k, k = 0 brightest.
 *
 * @param rgba output, PAL_SIZE * 4 bytes
 * @param base base colors
 * @param n number of base colors, at most PAL_BASE
 * @return entries written
 */
int pal_build(unsigned char *rgba, const Color *base, int n);

/**
 * @brief Rotate the shades within each base color
 *
 * @param rgba palette data
 * @param shift shade offset, any integer
 * @return none
 */
void pal_rotate(unsigned char *rgba, int shift);

/**
 * @brief Swap two palette entries
 *
 * @param rgba palette data
 * @param a first entry
 * @param b second entry
 * @return none
 */
void pal_swap(unsigned char *rgba, int a, int b);

#endif // PAL_H
