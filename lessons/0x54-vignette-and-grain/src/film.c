/**
 * @file film.c
 * @brief The film-effect helpers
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

#include "film.h"

unsigned grain_hash(int x, int y, int frame) {
  unsigned h = (unsigned)x * 73856093u ^ (unsigned)y * 19349663u ^
               (unsigned)frame * 83492791u;
  h ^= h >> 13;
  h *= 1274126177u;
  return h ^ (h >> 16);
}

float grain_value(int x, int y, int frame) {
  return (float)(grain_hash(x, y, frame) & 0xFFFFu) / 32767.5f - 1.0f;
}

float vignette_at(Vector2 uv, float strength) {
  float dx = uv.x - 0.5f, dy = uv.y - 0.5f;
  float v = 1.0f - (dx * dx + dy * dy) * strength * 2.0f;
  return v < 0.0f ? 0.0f : v;
}

/**
 * @brief Darken and grain one channel
 *
 * @param v channel
 * @param k vignette multiplier
 * @param g signed grain
 * @return clamped channel
 */
static unsigned char channel(unsigned char v, float k, float g) {
  float f = (float)v * k + g * 255.0f;
  return (unsigned char)(f < 0.0f ? 0.0f : (f > 255.0f ? 255.0f : f));
}

Color film_apply(Color c, Vector2 uv, int frame, float grain, float vignette) {
  float v = vignette_at(uv, vignette);
  float g =
      grain * grain_value((int)(uv.x * 800.0f), (int)(uv.y * 450.0f), frame);
  return (Color){channel(c.r, v, g), channel(c.g, v, g), channel(c.b, v, g),
                 c.a};
}
