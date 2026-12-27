/**
 * @file uvs.h
 * @brief Header for world-aligned wall and flat UVs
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

#ifndef UVS_H
#define UVS_H

#include "raylib.h"

/**
 * @brief Wall edge and texture parameters
 */
typedef struct {
  Vector2 a, b;   // Edge on the floor, from a to b.
  float bottom;   // Lower world height.
  float top;      // Upper world height.
  float scale;    // World units per texture repeat.
  Vector2 offset; // Texture offset in repeats.
} wuv_t;

/**
 * @brief World-aligned V at one height of a wall
 *
 * The bottom of the wall plays no part, so walls with different bottoms agree
 * at every height they share.
 *
 * @param w wall parameters
 * @param height world height
 * @return texture coordinate
 */
float wall_v(const wuv_t *w, float height);

/**
 * @brief Fill the four corner UVs of a wall span
 *
 * Corner order: bottom-a, bottom-b, top-b, top-a. V comes from the world
 * height, so textures line up across steps.
 *
 * @param uv receives four coordinates
 * @param w wall parameters
 * @return none
 */
void wall_uvs(Vector2 *uv, const wuv_t *w);

/**
 * @brief UV of a point on a horizontal surface
 *
 * @param p world xz
 * @param scale world units per repeat
 * @param offset texture offset
 * @return texture coordinate
 */
Vector2 flat_uv(Vector2 p, float scale, Vector2 offset);

#endif // UVS_H
