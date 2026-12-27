/**
 * @file fog.c
 * @brief The fog functions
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

#include "fog.h"
#include <math.h>

/**
 * @brief Blend one channel
 *
 * @param a start
 * @param b end
 * @param t amount
 * @return blended channel
 */
static unsigned char mix(unsigned char a, unsigned char b, float t) {
  float v = (float)a + ((float)b - (float)a) * t;
  return (unsigned char)(v < 0.0f ? 0.0f : (v > 255.0f ? 255.0f : v));
}

float fog_linear(const fog_t *f, float dist) {
  if (f->far <= f->near)
    return dist >= f->far ? 1.0f : 0.0f;
  float k = (dist - f->near) / (f->far - f->near);
  return k < 0.0f ? 0.0f : (k > 1.0f ? 1.0f : k);
}

float fog_exp(const fog_t *f, float dist) {
  float d = dist > 0.0f ? dist : 0.0f;
  return 1.0f - expf(-f->density * d);
}

Color fog_apply(const fog_t *f, Color c, float factor) {
  factor = factor < 0.0f ? 0.0f : (factor > 1.0f ? 1.0f : factor);
  return (Color){mix(c.r, f->color.r, factor), mix(c.g, f->color.g, factor),
                 mix(c.b, f->color.b, factor), c.a};
}
