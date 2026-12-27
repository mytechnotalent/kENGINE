/**
 * @file postfx.h
 * @brief Header for the post-processing helpers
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

#ifndef POSTFX_H
#define POSTFX_H

#include "raylib.h"

/**
 * @brief Fill a normalized Gaussian kernel
 *
 * @param out weights, 2 * radius + 1 entries
 * @param radius kernel radius
 * @param sigma standard deviation in samples
 * @return number of weights written
 */
int blur_weights(float *out, int radius, float sigma);

/**
 * @brief Blur one row of bytes, clamping at the edges
 *
 * @param in source, n bytes
 * @param out destination, n bytes
 * @param n length
 * @param w kernel weights
 * @param radius kernel radius
 * @return none
 */
void blur_1d(const unsigned char *in, unsigned char *out, int n, const float *w,
             int radius);

/**
 * @brief Perceptual brightness of a color
 *
 * @param c color
 * @return 0..255
 */
float luma(Color c);

/**
 * @brief Mix a color toward its grayscale
 *
 * @param c color
 * @param gray 0 keeps the color, 1 is fully gray
 * @return graded color, alpha unchanged
 */
Color grade(Color c, float gray);

/**
 * @brief Vignette multiplier at a normalized position
 *
 * @param uv position, 0..1
 * @param strength 0 disables the effect
 * @return 0..1 multiplier
 */
float vignette_at(Vector2 uv, float strength);

#endif // POSTFX_H
