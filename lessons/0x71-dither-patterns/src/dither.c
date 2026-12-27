/**
 * @file dither.c
 * @brief Palette dithering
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

#include "dither.h"
#include <math.h>

// Neighbor offsets and weights for error diffusion.
static const int OFFS[4][2] = {{1, 0}, {-1, 1}, {0, 1}, {1, 1}};
static const float WEIGHTS[4] = {7.0f / 16.0f, 3.0f / 16.0f, 5.0f / 16.0f,
                                 1.0f / 16.0f};
// Working image in floats.
static float work[DITHER_MAX * DITHER_MAX * 3];
// Its size.
static int work_w, work_h;

/**
 * @brief Clamp a float channel to a byte range
 *
 * @param v value
 * @return 0..255
 */
static float clampf(float v) {
  return v < 0.0f ? 0.0f : (v > 255.0f ? 255.0f : v);
}

/**
 * @brief Squared distance from a color to float channels
 *
 * @param p palette entry
 * @param r red
 * @param g green
 * @param b blue
 * @return squared distance
 */
static float dist2(const Color *p, float r, float g, float b) {
  float dr = r - (float)p->r, dg = g - (float)p->g, db = b - (float)p->b;
  return dr * dr + dg * dg + db * db;
}

/**
 * @brief Keep the best candidate
 *
 * @param i candidate index
 * @param d its distance
 * @param best best index, updated
 * @param bd best distance, updated
 * @return none
 */
static void consider(int i, float d, int *best, float *bd) {
  if (d < *bd)
    *best = i, *bd = d;
}

/**
 * @brief Nearest palette color to float channels
 *
 * @param pal palette
 * @param n count
 * @param r red
 * @param g green
 * @param b blue
 * @return closest entry
 */
static Color nearest_f(const Color *pal, int n, float r, float g, float b) {
  int best = 0;
  float bd = 1e30f;
  for (int i = 0; i < n; ++i)
    consider(i, dist2(&pal[i], r, g, b), &best, &bd);
  return pal[best];
}

/**
 * @brief 4x4 Bayer threshold
 *
 * @param x column
 * @param y row
 * @return 0..15
 */
static int bayer(int x, int y) {
  static const int M[4][4] = {
      {0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};
  return M[((y % 4) + 4) % 4][((x % 4) + 4) % 4];
}

Color quantize(const Color *pal, int n, Color c) {
  return nearest_f(pal, n, (float)c.r, (float)c.g, (float)c.b);
}

/**
 * @brief Squared distance from one palette entry to its nearest neighbor
 *
 * @param pal palette
 * @param n entries
 * @param i entry index
 * @return squared distance
 */
static float gap2(const Color *pal, int n, int i) {
  float best = 1e30f;
  for (int j = 0; j < n; ++j)
    if (j != i)
      best = fminf(best, dist2(&pal[j], (float)pal[i].r, (float)pal[i].g,
                               (float)pal[i].b));
  return best;
}

float dither_spread(const Color *pal, int n) {
  float sum = 0.0f;
  if (n < 2)
    return 0.0f;
  for (int i = 0; i < n; ++i)
    sum += sqrtf(gap2(pal, n, i));
  return sum / (float)n / sqrtf(3.0f);
}

Color quantize_dither(const Color *pal, int n, Color c, int x, int y) {
  float t = ((float)bayer(x, y) + 0.5f) / 16.0f - 0.5f;
  float k = t * dither_spread(pal, n);
  return nearest_f(pal, n, (float)c.r + k, (float)c.g + k, (float)c.b + k);
}

/**
 * @brief Copy the source into the float working buffer
 *
 * @param src pixels
 * @param w width
 * @param h height
 * @return none
 */
static void load_work(const Color *src, int w, int h) {
  for (int y = 0; y < h; ++y)
    for (int x = 0; x < w; ++x) {
      Color c = src[y * w + x];
      float *p = &work[(y * w + x) * 3];
      p[0] = (float)c.r, p[1] = (float)c.g, p[2] = (float)c.b;
    }
}

/**
 * @brief Push error into one neighbor
 *
 * @param x column
 * @param y row
 * @param e error vector
 * @param k weight
 * @return none
 */
static void spread(int x, int y, Vector3 e, float k) {
  if (x < 0 || y < 0 || x >= work_w || y >= work_h)
    return;
  float *p = &work[(y * work_w + x) * 3];
  p[0] = clampf(p[0] + e.x * k), p[1] = clampf(p[1] + e.y * k);
  p[2] = clampf(p[2] + e.z * k);
}

/**
 * @brief Quantize one pixel and diffuse its error
 *
 * @param pal palette
 * @param n count
 * @param x column
 * @param y row
 * @return chosen color
 */
static Color diffuse_pixel(const Color *pal, int n, int x, int y) {
  float *p = &work[(y * work_w + x) * 3];
  Color c = nearest_f(pal, n, p[0], p[1], p[2]);
  Vector3 e = {p[0] - (float)c.r, p[1] - (float)c.g, p[2] - (float)c.b};
  for (int k = 0; k < 4; ++k)
    spread(x + OFFS[k][0], y + OFFS[k][1], e, WEIGHTS[k]);
  return c;
}

/**
 * @brief Diffuse every pixel of the loaded work image
 *
 * @param pal palette
 * @param n palette size
 * @param dst destination
 * @param w width
 * @return none
 */
static void diffuse_all(const Color *pal, int n, Color *dst, int w) {
  for (int y = 0; y < work_h; ++y)
    for (int x = 0; x < w; ++x)
      dst[y * w + x] = diffuse_pixel(pal, n, x, y);
}

void diffuse(const Color *pal, int n, const Color *src, Color *dst, int w,
             int h) {
  if (w <= 0 || h <= 0 || w > DITHER_MAX || h > DITHER_MAX)
    return;
  work_w = w, work_h = h;
  load_work(src, w, h);
  diffuse_all(pal, n, dst, w);
}
