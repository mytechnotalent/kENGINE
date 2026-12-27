/**
 * @file light.c
 * @brief Light attenuation helpers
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

#include "light.h"
#include "raymath.h"

unsigned char light_attenuate(int base, float distance, float falloff) {
  float v = (float)base - distance * falloff;
  return (unsigned char)(v < 0.0f ? 0.0f : (v > 255.0f ? 255.0f : v));
}

unsigned char light_at(Vector3 p, Vector3 light, int base, float falloff) {
  return light_attenuate(base, Vector3Distance(p, light), falloff);
}

/**
 * @brief Scale one channel
 *
 * @param v channel 0..255
 * @param k multiplier
 * @return clamped channel
 */
static unsigned char scale(unsigned char v, float k) {
  float f = (float)v * k;
  return (unsigned char)(f < 0.0f ? 0.0f : (f > 255.0f ? 255.0f : f));
}

Color light_apply(Color c, unsigned char level) {
  float k = (float)level / 255.0f;
  return (Color){scale(c.r, k), scale(c.g, k), scale(c.b, k), c.a};
}

unsigned char light_band(unsigned char level, int bands) {
  if (bands <= 1)
    return level;
  int step = bands >= 256 ? 1 : 256 / bands;
  return (unsigned char)((level / step) * step);
}

unsigned char light_mix(unsigned char a, unsigned char b, float t) {
  float v = (float)a + ((float)b - (float)a) * t;
  return (unsigned char)(v < 0.0f ? 0.0f : (v > 255.0f ? 255.0f : v));
}
