/**
 * @file blend.h
 * @brief Header for the blend modes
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

#ifndef BLEND_H
#define BLEND_H

#include "raylib.h"

/**
 * @brief How a source color combines with what is behind it
 */
typedef enum {
  MIX_NONE,     // Destination unchanged.
  MIX_ALPHA,    // Source over destination.
  MIX_ADD,      // Source plus destination.
  MIX_MULTIPLY, // Source times destination.
  MIX_MODES,    // Number of modes.
} blend_mode_t;

/**
 * @brief Blend one color over another
 *
 * @param mode blend mode
 * @param src source color, drawn on top
 * @param dst destination color, already on screen
 * @return blended color with opaque alpha
 */
Color blend_apply(blend_mode_t mode, Color src, Color dst);

/**
 * @brief Display name of a mode
 *
 * @param mode blend mode
 * @return name, or "?" when out of range
 */
const char *blend_name(blend_mode_t mode);

/**
 * @brief Scale the color channels by the alpha channel
 *
 * @param c color
 * @return premultiplied color, same alpha
 */
Color blend_premultiply(Color c);

#endif // BLEND_H
