/**
 * @file alpha.c
 * @brief Alpha testing and dithering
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

#include "alpha.h"
#include <stddef.h>

// Names by mode.
static const char *NAMES[] = {"blend", "cutout", "dither"};

// The 4x4 Bayer matrix.
static const int BAYER[4][4] = {
    {0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};

bool alpha_pass(unsigned char a, unsigned char threshold) {
  return a >= threshold;
}

/**
 * @brief Positive remainder by four
 *
 * @param v value
 * @return 0..3
 */
static int mod4(int v) { return ((v % 4) + 4) % 4; }

int bayer4(int x, int y) { return BAYER[mod4(y)][mod4(x)]; }

bool dither_keep(unsigned char a, int x, int y) {
  return (int)a * 16 > bayer4(x, y) * 255 + 127;
}

const char *alpha_name(alpha_mode_t m) {
  if (m < 0 || m >= ALPHA_MODES)
    return "?";
  return NAMES[m];
}
