/**
 * @file postfx.c
 * @brief The post-processing helpers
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

#include "postfx.h"
#include <math.h>

int blur_weights(float *out, int radius, float sigma) {
  float sum = 0.0f;
  for (int i = -radius; i <= radius; ++i)
    sum += (out[i + radius] = expf(-(float)(i * i) / (2.0f * sigma * sigma)));
  for (int i = 0; i <= 2 * radius; ++i)
    out[i] /= sum;
  return 2 * radius + 1;
}

/**
 * @brief Clamp an index to a range
 *
 * @param i index
 * @param n length
 * @return valid index
 */
static int clamp_index(int i, int n) {
  return i < 0 ? 0 : (i >= n ? n - 1 : i);
}

/**
 * @brief Weighted sum around one sample
 *
 * @param in source
 * @param n length
 * @param i position
 * @param w weights
 * @param radius kernel radius
 * @return blurred byte
 */
static unsigned char sample(const unsigned char *in, int n, int i,
                            const float *w, int radius) {
  float sum = 0.0f;
  for (int k = -radius; k <= radius; ++k)
    sum += (float)in[clamp_index(i + k, n)] * w[k + radius];
  return (unsigned char)(sum < 0.0f ? 0.0f : (sum > 255.0f ? 255.0f : sum));
}

void blur_1d(const unsigned char *in, unsigned char *out, int n, const float *w,
             int radius) {
  for (int i = 0; i < n; ++i)
    out[i] = sample(in, n, i, w, radius);
}

float luma(Color c) {
  return 0.299f * (float)c.r + 0.587f * (float)c.g + 0.114f * (float)c.b;
}

/**
 * @brief Mix one channel toward a float value
 *
 * @param v channel
 * @param g target
 * @param t amount
 * @return clamped channel
 */
static unsigned char mixc(unsigned char v, float g, float t) {
  float f = (float)v + (g - (float)v) * t;
  return (unsigned char)(f < 0.0f ? 0.0f : (f > 255.0f ? 255.0f : f));
}

Color grade(Color c, float gray) {
  float g = luma(c);
  return (Color){mixc(c.r, g, gray), mixc(c.g, g, gray), mixc(c.b, g, gray),
                 c.a};
}

float vignette_at(Vector2 uv, float strength) {
  float dx = uv.x - 0.5f, dy = uv.y - 0.5f;
  float v = 1.0f - (dx * dx + dy * dy) * strength * 2.0f;
  return v < 0.0f ? 0.0f : v;
}
