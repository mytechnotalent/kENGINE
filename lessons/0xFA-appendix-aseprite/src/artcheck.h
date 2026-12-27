/**
 * @file artcheck.h
 * @brief Header for checking an exported sheet
 * @author Kevin Thomas
 * @date December 26, 2026
 *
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

#ifndef ARTCHECK_H
#define ARTCHECK_H

#include "aseprite.h"
#include "palette.h"
#include "raylib.h"
#include <stdbool.h>

/**
 * @brief What was found in one sheet
 */
typedef struct {
  bool fits;             // The frames lie inside a picture of the right size.
  int visible;           // Pixels that are not see-through.
  int foreign;           // Visible pixels with a color outside the palette.
  int empty;             // Frames without a visible pixel.
  int used[PALETTE_MAX]; // Pixels per palette entry.
} art_t;

/**
 * @brief Compare a sheet with its description and the palette
 *
 * @param a receives the findings
 * @param s description from the JSON file
 * @param img picture
 * @param p palette
 * @return true when nothing is wrong
 */
bool art_check(art_t *a, const ase_sheet_t *s, const Image *img,
               const palette_t *p);

/**
 * @brief Number of different colors in a sheet
 *
 * @param a findings
 * @return palette entries with at least one pixel
 */
int art_colors(const art_t *a);

/**
 * @brief Load NAME.json and NAME.png, check them and print the result
 *
 * @param name path without its ending, such as assets/coin
 * @return true when nothing is wrong
 */
bool art_file(const char *name);

#endif // ARTCHECK_H
