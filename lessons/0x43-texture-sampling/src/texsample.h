/**
 * @file texsample.h
 * @brief Header for the CPU texture sampler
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

#ifndef TEXSAMPLE_H
#define TEXSAMPLE_H

#include "raylib.h"

/**
 * @brief How coordinates outside the image are handled
 */
typedef enum {
  WRAP_REPEAT, // Tile.
  WRAP_CLAMP,  // Stretch the edge.
  WRAP_MIRROR, // Flip each copy.
  WRAP_MODES,  // Number of modes.
} wrap_t;

/**
 * @brief A CPU image to sample
 */
typedef struct {
  Color *px; // Pixels, row-major.
  int w;     // Width.
  int h;     // Height.
} image_t;

/**
 * @brief Wrap one coordinate into a range
 *
 * @param i coordinate
 * @param n size
 * @param mode wrap mode
 * @return index in 0..n-1
 */
int tex_wrap(int i, int n, wrap_t mode);

/**
 * @brief Nearest-neighbor sample
 *
 * @param t image
 * @param uv texture coordinate
 * @param mode wrap mode
 * @return sampled color
 */
Color tex_nearest(const image_t *t, Vector2 uv, wrap_t mode);

/**
 * @brief Bilinear sample
 *
 * @param t image
 * @param uv texture coordinate
 * @param mode wrap mode
 * @return sampled color
 */
Color tex_bilinear(const image_t *t, Vector2 uv, wrap_t mode);

/**
 * @brief Mip level for a footprint
 *
 * @param texels_per_pixel how many texels one screen pixel covers
 * @return level, rounded to the nearest power of two, 0 when magnified
 */
int tex_mip_level(float texels_per_pixel);

#endif // TEXSAMPLE_H
