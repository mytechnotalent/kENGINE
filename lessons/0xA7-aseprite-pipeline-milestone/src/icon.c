/**
 * @file icon.c
 * @brief Icon pixels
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

#include "icon.h"

/**
 * @brief Clear all pixels
 *
 * @param i icon
 * @return none
 */
static void clear_pixels(icon_t *i) {
  for (int y = 0; y < i->h; ++y)
    for (int x = 0; x < i->w; ++x)
      i->pixels[y * i->w + x] = BLANK;
}

void icon_init(icon_t *i, int w, int h) {
  i->w = w > 0 && w <= ICON_MAX ? w : 1;
  i->h = h > 0 && h <= ICON_MAX ? h : 1;
  clear_pixels(i);
}

void icon_set(icon_t *i, int x, int y, Color c) {
  if (!icon_in_bounds(i, x, y))
    return;
  i->pixels[y * i->w + x] = c;
}

Color icon_get(const icon_t *i, int x, int y) {
  if (!icon_in_bounds(i, x, y))
    return BLANK;
  return i->pixels[y * i->w + x];
}

bool icon_in_bounds(const icon_t *i, int x, int y) {
  return x >= 0 && x < i->w && y >= 0 && y < i->h;
}

int icon_count(const icon_t *i) { return i->w * i->h; }

/**
 * @brief Copy an image into an icon
 *
 * @param i icon
 * @param img image that fits
 * @return none
 */
static void copy_image(icon_t *i, Image img) {
  icon_init(i, img.width, img.height);
  for (int y = 0; y < i->h; ++y)
    for (int x = 0; x < i->w; ++x)
      icon_set(i, x, y, GetImageColor(img, x, y));
}

bool icon_load(icon_t *i, const char *path) {
  Image img = LoadImage(path);
  bool fits = img.data && img.width <= ICON_MAX && img.height <= ICON_MAX;
  if (fits)
    copy_image(i, img);
  UnloadImage(img);
  return fits;
}

Image icon_image(icon_t *i) {
  return (Image){i->pixels, i->w, i->h, 1, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8};
}
