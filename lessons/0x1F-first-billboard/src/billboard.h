/**
 * @file billboard.h
 * @brief Header for camera-facing quad math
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

#ifndef BILLBOARD_H
#define BILLBOARD_H

#include "raylib.h"

// Corners of one billboard.
#define QUAD_CORNERS 4

/**
 * @brief The four corners of a camera-facing square
 */
typedef struct {
  Vector3 corners[QUAD_CORNERS]; // Around the quad in order.
} quad_t;

/**
 * @brief Build a camera-facing quad
 *
 * Directly above or below the center, the world x axis serves as "right".
 *
 * @param eye camera position
 * @param at quad center
 * @param size side length in world units
 * @return quad corners
 */
quad_t billboard_quad(Vector3 eye, Vector3 at, float size);

/**
 * @brief Center of a sprite that stands on a point
 *
 * @param feet bottom center of the sprite
 * @param size side length in world units
 * @return center to draw it at
 */
Vector3 billboard_center(Vector3 feet, float size);

/**
 * @brief Source rectangle of one frame in a sheet
 *
 * @param frame frame index
 * @param columns frames per row
 * @param fw frame width
 * @param fh frame height
 * @return source rectangle
 */
Rectangle billboard_frame(int frame, int columns, int fw, int fh);

/**
 * @brief Rotation frame of a sprite seen from an eye
 *
 * @param eye camera position
 * @param at sprite position
 * @param rotations number of rotation frames
 * @return frame index in [0, rotations)
 */
int billboard_rotation(Vector3 eye, Vector3 at, int rotations);

#endif // BILLBOARD_H
