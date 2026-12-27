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

// Maximum size of a palette text in bytes, terminator included.
#define PALETTE_TEXT 4096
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
 * @return true when the text fits in PALETTE_TEXT and has a color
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
 * @brief Wrap an index around both ends of the palette
 *
 * @param p palette
 * @param i index, may be negative or too large
 * @return index in 0..count-1, or 0 for an empty palette
 */
int palette_wrap(const palette_t *p, int i);

/**
 * @brief Index of an exact color
 *
 * @param p palette
 * @param c color
 * @return index, or -1 when missing
 */
int palette_find(const palette_t *p, Color c);

#endif // PALETTE_H
