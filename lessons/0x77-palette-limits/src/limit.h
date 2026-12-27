/**
 * @file limit.h
 * @brief Header for palette limiting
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
 * FROM, CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS
 * IN THE SOFTWARE.
 */

#ifndef LIMIT_H
#define LIMIT_H

#include "raylib.h"

// Maximum palette entries handled.
#define LIMIT_PAL 64

/**
 * @brief Metrics from matching an image to a palette
 */
typedef struct {
  int off;        // Pixels not exactly in the palette.
  int used;       // Palette entries used after reduction.
  float mean_err; // Mean nearest distance.
  float max_err;  // Worst nearest distance.
} limit_stats_t;

/**
 * @brief Nearest palette index by squared RGB distance
 *
 * @param pal palette
 * @param pn count
 * @param c color
 * @return index
 */
int limit_nearest(const Color *pal, int pn, Color c);

/**
 * @brief Measure how far an image is from a palette
 *
 * @param img pixels
 * @param n count
 * @param pal palette
 * @param pn count, at most LIMIT_PAL
 * @return metrics
 */
limit_stats_t limit_analyze(const Color *img, int n, const Color *pal, int pn);

/**
 * @brief Snap every pixel to its nearest palette entry, in place
 *
 * @param img pixels
 * @param n count
 * @param pal palette
 * @param pn count
 * @return none
 */
void limit_reduce(Color *img, int n, const Color *pal, int pn);

#endif // LIMIT_H
