/**
 * @file pal.c
 * @brief Palette texture data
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

#include "pal.h"
#include <string.h>

/**
 * @brief Write one shaded entry
 *
 * @param rgba palette data
 * @param index entry index
 * @param c base color
 * @param k shade, 1 bright to 0 dark
 * @return none
 */
static void write_shade(unsigned char *rgba, int index, Color c, float k) {
  rgba[index * 4] = (unsigned char)((float)c.r * k);
  rgba[index * 4 + 1] = (unsigned char)((float)c.g * k);
  rgba[index * 4 + 2] = (unsigned char)((float)c.b * k);
  rgba[index * 4 + 3] = 255;
}

int pal_build(unsigned char *rgba, const Color *base, int n) {
  int count = n < PAL_BASE ? n : PAL_BASE;
  for (int i = 0; i < count; ++i)
    for (int k = 0; k < PAL_SHADES; ++k)
      write_shade(rgba, i * PAL_SHADES + k, base[i],
                  1.0f - (float)k / (float)(PAL_SHADES - 1));
  return count;
}

/**
 * @brief Shade offset wrapped into a row
 *
 * @param k shade
 * @param shift offset
 * @return 0..PAL_SHADES-1
 */
static int rot_index(int k, int shift) {
  return ((k + shift) % PAL_SHADES + PAL_SHADES) % PAL_SHADES;
}

/**
 * @brief Source entry for a rotated shade
 *
 * @param copy original palette data
 * @param i destination entry
 * @param shift shade offset
 * @return pointer to four source bytes
 */
static const unsigned char *source(const unsigned char *copy, int i,
                                   int shift) {
  int base = (i / PAL_SHADES) * PAL_SHADES;
  return copy + (base + rot_index(i % PAL_SHADES, shift)) * 4;
}

void pal_rotate(unsigned char *rgba, int shift) {
  unsigned char copy[PAL_SIZE * 4];
  memcpy(copy, rgba, sizeof(copy));
  for (int i = 0; i < PAL_SIZE; ++i)
    memcpy(rgba + i * 4, source(copy, i, shift), 4);
}

void pal_swap(unsigned char *rgba, int a, int b) {
  unsigned char t[4];
  if (a < 0 || b < 0 || a >= PAL_SIZE || b >= PAL_SIZE)
    return;
  memcpy(t, rgba + a * 4, 4);
  memcpy(rgba + a * 4, rgba + b * 4, 4);
  memcpy(rgba + b * 4, t, 4);
}
