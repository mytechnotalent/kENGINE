/**
 * @file view2d.h
 * @brief Header for the 2D camera transform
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

#ifndef VIEW2D_H
#define VIEW2D_H

#include "raylib.h"

/**
 * @brief A 2D camera: a center point and a zoom
 */
typedef struct {
  Vector2 target; // World point shown at the screen center.
  float zoom;     // Screen pixels per world unit.
} view2d_t;

/**
 * @brief Convert a world point to screen pixels
 *
 * @param v camera
 * @param world world point
 * @param center screen center in pixels
 * @return screen point
 */
Vector2 view2d_to_screen(const view2d_t *v, Vector2 world, Vector2 center);

/**
 * @brief Convert screen pixels back to world units
 *
 * @param v camera, zoom must be positive
 * @param screen screen point
 * @param center screen center in pixels
 * @return world point
 */
Vector2 view2d_to_world(const view2d_t *v, Vector2 screen, Vector2 center);

/**
 * @brief Clamp a zoom to a range
 *
 * @param zoom wanted zoom
 * @param min lowest allowed
 * @param max highest allowed
 * @return clamped zoom
 */
float view2d_clamp_zoom(float zoom, float min, float max);

#endif // VIEW2D_H
