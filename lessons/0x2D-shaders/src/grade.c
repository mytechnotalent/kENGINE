/**
 * @file grade.c
 * @brief The CPU reference of the CRT effect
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

#include "grade.h"
#include <math.h>

/**
 * @brief Darken toward the edges
 *
 * @param uv normalized position
 * @param strength effect amount
 * @return multiplier in 0..1
 */
static float vignette(Vector2 uv, float strength) {
  float dx = uv.x - 0.5f, dy = uv.y - 0.5f;
  float v = 1.0f - (dx * dx + dy * dy) * strength * 2.0f;
  return v < 0.0f ? 0.0f : v;
}

/**
 * @brief Horizontal scanline multiplier
 *
 * @param y normalized row
 * @param time seconds
 * @param strength effect amount
 * @return multiplier in 0..1
 */
static float scanline(float y, float time, float strength) {
  float wave = 0.5f + 0.5f * sinf(y * 180.0f + time * 6.0f);
  return 1.0f - 0.15f * strength * wave;
}

/**
 * @brief Scale one channel and clamp it
 *
 * @param v channel 0..255
 * @param k multiplier
 * @return clamped channel
 */
static unsigned char channel(unsigned char v, float k) {
  float f = (float)v * k;
  return (unsigned char)(f < 0.0f ? 0.0f : (f > 255.0f ? 255.0f : f));
}

Color grade_pixel(Color in, Vector2 uv, float time, float strength) {
  float k = vignette(uv, strength) * scanline(uv.y, time, strength);
  return (Color){channel(in.r, k), channel(in.g, k), channel(in.b, k), in.a};
}
