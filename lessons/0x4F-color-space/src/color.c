/**
 * @file color.c
 * @brief Color-space conversions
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

#include "color.h"
#include "raymath.h"
#include <math.h>

float srgb_to_linear(float c) {
  c = c < 0.0f ? 0.0f : (c > 1.0f ? 1.0f : c);
  return c <= 0.04045f ? c / 12.92f : powf((c + 0.055f) / 1.055f, 2.4f);
}

float linear_to_srgb(float c) {
  c = c < 0.0f ? 0.0f : (c > 1.0f ? 1.0f : c);
  return c <= 0.0031308f ? c * 12.92f : 1.055f * powf(c, 1.0f / 2.4f) - 0.055f;
}

/**
 * @brief One encoded byte as linear light
 *
 * @param v byte
 * @return linear value
 */
static float to_linear(unsigned char v) {
  return srgb_to_linear((float)v / 255.0f);
}

/**
 * @brief Linear light as a rounded encoded byte
 *
 * @param v linear value
 * @return byte
 */
static unsigned char to_byte(float v) {
  return (unsigned char)(linear_to_srgb(v) * 255.0f + 0.5f);
}

/**
 * @brief Mix two bytes with rounding
 *
 * @param a start
 * @param b end
 * @param t fraction
 * @return mixed byte
 */
static unsigned char mixb(unsigned char a, unsigned char b, float t) {
  return (unsigned char)((float)a + ((float)b - (float)a) * t + 0.5f);
}

Color color_lerp_srgb(Color a, Color b, float t) {
  return (Color){mixb(a.r, b.r, t), mixb(a.g, b.g, t), mixb(a.b, b.b, t), 255};
}

/**
 * @brief Mix two bytes in linear light
 *
 * @param a start
 * @param b end
 * @param t fraction
 * @return mixed byte
 */
static unsigned char lin_mix(unsigned char a, unsigned char b, float t) {
  return to_byte(Lerp(to_linear(a), to_linear(b), t));
}

Color color_lerp_linear(Color a, Color b, float t) {
  return (Color){lin_mix(a.r, b.r, t), lin_mix(a.g, b.g, t),
                 lin_mix(a.b, b.b, t), 255};
}
