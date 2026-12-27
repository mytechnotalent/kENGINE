/**
 * @file film.h
 * @brief Header for the film-effect helpers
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

#ifndef FILM_H
#define FILM_H

#include "raylib.h"

/**
 * @brief Hash a pixel coordinate and frame to a 32-bit value
 *
 * @param x column
 * @param y row
 * @param frame frame number
 * @return hash
 */
unsigned grain_hash(int x, int y, int frame);

/**
 * @brief Signed grain at a pixel and frame
 *
 * @param x column
 * @param y row
 * @param frame frame number
 * @return value in -1..1
 */
float grain_value(int x, int y, int frame);

/**
 * @brief Vignette multiplier at a normalized position
 *
 * @param uv position, 0..1
 * @param strength 0 disables the effect
 * @return 0..1 multiplier
 */
float vignette_at(Vector2 uv, float strength);

/**
 * @brief Apply vignette and grain to one color
 *
 * @param c color
 * @param uv normalized position
 * @param frame frame number
 * @param grain grain amount, 0 leaves the color clean
 * @param vignette vignette strength
 * @return adjusted color, alpha unchanged
 */
Color film_apply(Color c, Vector2 uv, int frame, float grain, float vignette);

#endif // FILM_H
