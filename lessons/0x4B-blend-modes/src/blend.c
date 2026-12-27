/**
 * @file blend.c
 * @brief The blend modes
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
 * FROM, CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS
 * IN THE SOFTWARE.
 */

#include "blend.h"

// Names by mode.
static const char *NAMES[] = {"none", "alpha", "add", "multiply"};

/**
 * @brief Linear mix of two channels
 *
 * @param a start
 * @param b end
 * @param t amount
 * @return mixed channel
 */
static unsigned char mix(unsigned char a, unsigned char b, float t) {
  float v = (float)a + ((float)b - (float)a) * t;
  return (unsigned char)(v < 0.0f ? 0.0f : (v > 255.0f ? 255.0f : v));
}

/**
 * @brief Saturating sum of two channels
 *
 * @param a first
 * @param b second
 * @return clamped sum
 */
static unsigned char sat(unsigned char a, unsigned char b) {
  int v = (int)a + (int)b;
  return (unsigned char)(v > 255 ? 255 : v);
}

/**
 * @brief Product of two channels scaled back to 0..255
 *
 * @param a first
 * @param b second
 * @return product
 */
static unsigned char mul(unsigned char a, unsigned char b) {
  return (unsigned char)(((int)a * (int)b + 127) / 255);
}

/**
 * @brief Source-over blend using the source alpha
 *
 * @param src source
 * @param dst destination
 * @return blended color
 */
static Color alpha(Color src, Color dst) {
  float a = (float)src.a / 255.0f;
  return (Color){mix(dst.r, src.r, a), mix(dst.g, src.g, a),
                 mix(dst.b, src.b, a), 255};
}

/**
 * @brief Additive blend, source scaled by its alpha
 *
 * @param src source
 * @param dst destination
 * @return color
 */
static Color add(Color src, Color dst) {
  return (Color){sat(mul(src.r, src.a), dst.r), sat(mul(src.g, src.a), dst.g),
                 sat(mul(src.b, src.a), dst.b), 255};
}

/**
 * @brief Multiplicative blend, for a premultiplied source
 *
 * @param src source
 * @param dst destination
 * @return color
 */
static Color multiply(Color src, Color dst) {
  unsigned char rest = (unsigned char)(255 - src.a);
  return (Color){sat(mul(src.r, dst.r), mul(dst.r, rest)),
                 sat(mul(src.g, dst.g), mul(dst.g, rest)),
                 sat(mul(src.b, dst.b), mul(dst.b, rest)), 255};
}

Color blend_premultiply(Color c) {
  return (Color){mul(c.r, c.a), mul(c.g, c.a), mul(c.b, c.a), c.a};
}

Color blend_apply(blend_mode_t mode, Color src, Color dst) {
  if (mode == MIX_ADD)
    return add(src, dst);
  if (mode == MIX_MULTIPLY)
    return multiply(src, dst);
  return mode == MIX_ALPHA ? alpha(src, dst) : dst;
}

const char *blend_name(blend_mode_t mode) {
  if (mode < 0 || mode >= MIX_MODES)
    return "?";
  return NAMES[mode];
}
