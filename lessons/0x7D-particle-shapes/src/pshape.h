/**
 * @file pshape.h
 * @brief Header for particle draw geometry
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

#ifndef PSHAPE_H
#define PSHAPE_H

#include "raylib.h"

/**
 * @brief Kinds of particle drawing
 */
typedef enum {
  PS_POINT,  // Small dot.
  PS_STREAK, // Line along the velocity.
  PS_RING,   // Expanding outline.
  PS_KINDS,  // Number of kinds.
} pshape_t;

/**
 * @brief Geometry for one particle draw
 */
typedef struct {
  Vector2 a;    // Start or center.
  Vector2 b;    // Streak end.
  float radius; // Dot radius, streak width, ring radius.
  float alpha;  // 0..1 opacity.
} pdraw_t;

/**
 * @brief Compute the draw geometry of one particle
 *
 * @param kind drawing kind
 * @param pos center
 * @param vel velocity
 * @param size base size in pixels
 * @param life remaining life, 0..1
 * @return geometry
 */
pdraw_t shape_of(pshape_t kind, Vector2 pos, Vector2 vel, float size,
                 float life);

#endif // PSHAPE_H
