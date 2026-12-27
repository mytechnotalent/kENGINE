/**
 * @file color.h
 * @brief Header for color-space conversions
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

#ifndef COLOR_H
#define COLOR_H

#include "raylib.h"

/**
 * @brief Convert one sRGB-encoded channel to linear light
 *
 * @param c channel, 0..1, clamped
 * @return linear value 0..1
 */
float srgb_to_linear(float c);

/**
 * @brief Convert one linear channel to sRGB
 *
 * @param c channel, 0..1, clamped
 * @return encoded value 0..1
 */
float linear_to_srgb(float c);

/**
 * @brief Interpolate a color directly in sRGB space
 *
 * Fast, and its steps look fairly even to the eye, but it is not how light
 * mixes.
 *
 * @param a start color
 * @param b end color
 * @param t fraction, 0..1
 * @return mixed color
 */
Color color_lerp_srgb(Color a, Color b, float t);

/**
 * @brief Interpolate a color in linear light
 *
 * Converts both ends, mixes, and converts back.
 *
 * @param a start color
 * @param b end color
 * @param t fraction, 0..1
 * @return mixed color
 */
Color color_lerp_linear(Color a, Color b, float t);

#endif // COLOR_H
