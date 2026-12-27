/**
 * @file texsample.c
 * @brief The CPU texture sampler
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

#include "texsample.h"
#include "raymath.h"
#include <math.h>

int tex_wrap(int i, int n, wrap_t mode) {
  if (mode == WRAP_CLAMP)
    return i < 0 ? 0 : (i >= n ? n - 1 : i);
  int k = ((i % n) + n) % n;
  int copy = (int)floorf((float)i / (float)n);
  return mode == WRAP_MIRROR && (copy & 1) ? n - 1 - k : k;
}

/**
 * @brief One wrapped texel
 *
 * @param t image
 * @param x column
 * @param y row
 * @param mode wrap mode
 * @return color
 */
static Color tex_pixel(const image_t *t, int x, int y, wrap_t mode) {
  return t->px[tex_wrap(y, t->h, mode) * t->w + tex_wrap(x, t->w, mode)];
}

Color tex_nearest(const image_t *t, Vector2 uv, wrap_t mode) {
  int x = (int)floorf(uv.x * (float)t->w);
  int y = (int)floorf(uv.y * (float)t->h);
  return tex_pixel(t, x, y, mode);
}

/**
 * @brief Texel indices and fractions around a UV
 *
 * @param uv texture coordinate
 * @param t image
 * @param x receives the left column
 * @param y receives the top row
 * @param tx receives the x fraction
 * @param ty receives the y fraction
 * @return none
 */
static void sample_cell(Vector2 uv, const image_t *t, int *x, int *y, float *tx,
                        float *ty) {
  float fx = uv.x * (float)t->w - 0.5f, fy = uv.y * (float)t->h - 0.5f;
  *x = (int)floorf(fx), *y = (int)floorf(fy);
  *tx = fx - (float)*x, *ty = fy - (float)*y;
}

/**
 * @brief Blend one row of texels
 *
 * @param t image
 * @param x left column
 * @param y row
 * @param mode wrap mode
 * @param tx horizontal fraction
 * @return blended color
 */
static Color row_blend(const image_t *t, int x, int y, wrap_t mode, float tx) {
  Color a = tex_pixel(t, x, y, mode), b = tex_pixel(t, x + 1, y, mode);
  return ColorLerp(a, b, tx);
}

Color tex_bilinear(const image_t *t, Vector2 uv, wrap_t mode) {
  int x, y;
  float tx, ty;
  sample_cell(uv, t, &x, &y, &tx, &ty);
  Color top = row_blend(t, x, y, mode, tx);
  Color bot = row_blend(t, x, y + 1, mode, tx);
  return ColorLerp(top, bot, ty);
}

int tex_mip_level(float texels_per_pixel) {
  if (texels_per_pixel <= 1.0f)
    return 0;
  return (int)floorf(log2f(texels_per_pixel) + 0.5f);
}
