/**
 * @file palette.h
 * @brief Header for the shared 64-color palette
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

#ifndef PALETTE_H
#define PALETTE_H

#include "raylib.h"
#include <stdbool.h>

// Maximum palette entries.
#define PALETTE_MAX 64
// Entry that means "draw nothing here".
#define PALETTE_CLEAR 0
// Entry that holds black.
#define PALETTE_BLACK 1

/**
 * @brief A list of colors
 */
typedef struct {
  Color colors[PALETTE_MAX]; // Entries in order.
  int count;                 // Number used.
} palette_t;

/**
 * @brief Fill in the kENGINE palette: transparent, black and a 4x4x4 color cube
 *
 * @param p palette
 * @return none
 */
void palette_init(palette_t *p);

/**
 * @brief Number of entries
 *
 * @param p palette
 * @return entry count
 */
int palette_count(const palette_t *p);

/**
 * @brief One entry
 *
 * @param p palette
 * @param i entry number
 * @return color, BLANK when out of range
 */
Color palette_color(const palette_t *p, int i);

/**
 * @brief Find an exact color
 *
 * @param p palette
 * @param c color
 * @return entry number, or -1
 */
int palette_find(const palette_t *p, Color c);

/**
 * @brief Find the closest color
 *
 * @param p palette
 * @param c color
 * @return entry number, 0 for a transparent color, -1 when the palette is empty
 */
int palette_nearest(const palette_t *p, Color c);

/**
 * @brief Write the palette as a GIMP palette file, which Aseprite opens
 *
 * @param p palette
 * @param path file path
 * @return true when the whole file was written
 */
bool palette_save_gpl(const palette_t *p, const char *path);

#endif // PALETTE_H
