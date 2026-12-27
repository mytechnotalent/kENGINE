/**
 * @file icon.h
 * @brief Header for icon pixels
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

#ifndef ICON_H
#define ICON_H

#include "raylib.h"
#include <stdbool.h>

// Maximum icon dimension.
#define ICON_MAX 64

/**
 * @brief An icon's pixels
 */
typedef struct {
  int w;                             // Width.
  int h;                             // Height.
  Color pixels[ICON_MAX * ICON_MAX]; // Pixel data.
} icon_t;

/**
 * @brief Start an empty icon
 *
 * @param i icon
 * @param w width
 * @param h height
 * @return none
 */
void icon_init(icon_t *i, int w, int h);

/**
 * @brief Set one pixel
 *
 * @param i icon
 * @param x x
 * @param y y
 * @param c color
 * @return none
 */
void icon_set(icon_t *i, int x, int y, Color c);

/**
 * @brief Read one pixel
 *
 * @param i icon
 * @param x x
 * @param y y
 * @return color, or BLANK when out of range
 */
Color icon_get(const icon_t *i, int x, int y);

/**
 * @brief Whether a point is inside the icon
 *
 * @param i icon
 * @param x x
 * @param y y
 * @return true when inside
 */
bool icon_in_bounds(const icon_t *i, int x, int y);

/**
 * @brief Total pixel count
 *
 * @param i icon
 * @return count
 */
int icon_count(const icon_t *i);

/**
 * @brief Load an image file into an icon
 *
 * @param i icon, unchanged on failure
 * @param path image file, at most 64x64
 * @return true when loaded
 */
bool icon_load(icon_t *i, const char *path);

/**
 * @brief View an icon as a raylib image without copying it
 *
 * @param i icon, which must outlive the view
 * @return image that must not be unloaded
 */
Image icon_image(icon_t *i);

#endif // ICON_H
