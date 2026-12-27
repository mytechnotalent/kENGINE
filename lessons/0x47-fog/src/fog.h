/**
 * @file fog.h
 * @brief Header for the fog functions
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

#ifndef FOG_H
#define FOG_H

#include "raylib.h"

/**
 * @brief Fog settings
 */
typedef struct {
  Color color;   // Fog and background color.
  float near;    // Linear fog start distance.
  float far;     // Linear fog end distance.
  float density; // Exponential density per world unit.
} fog_t;

/**
 * @brief Linear fog factor
 *
 * @param f fog
 * @param dist distance from the eye
 * @return 0 near the eye, 1 past the far distance
 */
float fog_linear(const fog_t *f, float dist);

/**
 * @brief Exponential fog factor
 *
 * @param f fog
 * @param dist distance from the eye
 * @return 0 at the eye, approaching 1 far away
 */
float fog_exp(const fog_t *f, float dist);

/**
 * @brief Blend a color toward the fog color
 *
 * @param f fog
 * @param c object color
 * @param factor fog amount, 0 for the object and 1 for full fog
 * @return blended color, alpha unchanged
 */
Color fog_apply(const fog_t *f, Color c, float factor);

#endif // FOG_H
