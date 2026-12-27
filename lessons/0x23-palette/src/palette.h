/**
 * @file palette.h
 * @brief Header for loading and querying color palettes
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

#ifndef PALETTE_H
#define PALETTE_H

#include "raylib.h"
#include <stdbool.h>

// Maximum palette entries.
#define PALETTE_MAX 64

/**
 * @brief A list of colors
 */
typedef struct {
  Color colors[PALETTE_MAX]; // Entries in order.
  int count;                 // Number used.
} palette_t;

/**
 * @brief Parse a GIMP palette (.gpl) text
 *
 * @param p palette
 * @param text palette text
 * @return true when at least one color was found
 */
bool palette_parse(palette_t *p, const char *text);

/**
 * @brief Load a .gpl file
 *
 * @param p palette
 * @param path file path
 * @return true on success
 */
bool palette_load(palette_t *p, const char *path);

/**
 * @brief Color at an index
 *
 * @param p palette
 * @param i index
 * @return color, or BLANK when out of range
 */
Color palette_at(const palette_t *p, int i);

/**
 * @brief Index of an exact color
 *
 * @param p palette
 * @param c color
 * @return index, or -1 when missing
 */
int palette_find(const palette_t *p, Color c);

/**
 * @brief Nearest palette index by squared RGB distance
 *
 * @param p palette
 * @param c color
 * @return index, or -1 when the palette is empty
 */
int palette_nearest(const palette_t *p, Color c);

/**
 * @brief Swap two entries
 *
 * @param p palette
 * @param a first index
 * @param b second index
 * @return none
 */
void palette_swap(palette_t *p, int a, int b);

/**
 * @brief Copy one palette over another
 *
 * @param dst destination
 * @param src source
 * @return none
 */
void palette_copy(palette_t *dst, const palette_t *src);

/**
 * @brief Blend one color toward another
 *
 * @param a start color
 * @param b end color
 * @param t blend amount, 0 for a and 1 for b
 * @return blended color
 */
Color palette_blend(Color a, Color b, float t);

/**
 * @brief Blend every entry toward a color
 *
 * @param p palette
 * @param tint target color
 * @param amount blend amount, 0 leaves the palette unchanged
 * @return none
 */
void palette_tint(palette_t *p, Color tint, float amount);

#endif // PALETTE_H
