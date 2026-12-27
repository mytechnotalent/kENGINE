/**
 * @file light.h
 * @brief Header for light attenuation helpers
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

#ifndef LIGHT_H
#define LIGHT_H

#include "raylib.h"

// Colormap bands used by the demo.
#define LIGHT_BANDS 8

/**
 * @brief Attenuate a light level by distance
 *
 * @param base base level, 0..255
 * @param distance distance from the light
 * @param falloff level lost per world unit
 * @return level clamped to 0..255
 */
unsigned char light_attenuate(int base, float distance, float falloff);

/**
 * @brief Light level at a point lit by one point light
 *
 * @param p lit point
 * @param light light position
 * @param base level at the light itself
 * @param falloff level lost per world unit
 * @return level clamped to 0..255
 */
unsigned char light_at(Vector3 p, Vector3 light, int base, float falloff);

/**
 * @brief Scale a color by a light level
 *
 * @param c color
 * @param level light level, 0..255
 * @return darkened color, alpha unchanged
 */
Color light_apply(Color c, unsigned char level);

/**
 * @brief Quantize a level into bands, like a colormap
 *
 * @param level light level
 * @param bands number of bands; 1 or less leaves the level unchanged, and
 * 256 or more keeps every level
 * @return the band's level
 */
unsigned char light_band(unsigned char level, int bands);

/**
 * @brief Blend two light levels
 *
 * @param a first level
 * @param b second level
 * @param t fraction, 0 for a and 1 for b
 * @return blended level
 */
unsigned char light_mix(unsigned char a, unsigned char b, float t);

#endif // LIGHT_H
