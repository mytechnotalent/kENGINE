/**
 * @file quad.h
 * @brief Header for wall and floor quads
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

#ifndef QUAD_H
#define QUAD_H

#include "raylib.h"

/**
 * @brief A quad with corners and matching texture coordinates
 */
typedef struct {
  Vector3 corners[4]; // Corners, counter-clockwise from the front.
  Vector2 uvs[4];     // Texture coordinates per corner.
} quad_t;

/**
 * @brief A vertical wall between two floor points
 *
 * The normal points to the right of the a-to-b direction, so walking a
 * room's perimeter clockwise (in y-down coordinates) faces the walls inward.
 *
 * @param a first floor point
 * @param b second floor point
 * @param height wall height
 * @param tex_scale world units per texture repeat
 * @return wall quad
 */
quad_t quad_wall(Vector2 a, Vector2 b, float height, float tex_scale);

/**
 * @brief A horizontal floor rectangle
 *
 * @param r rectangle on the xz plane
 * @param y height
 * @param tex_scale world units per texture repeat
 * @return floor quad facing up
 */
quad_t quad_floor(Rectangle r, float y, float tex_scale);

/**
 * @brief Unit normal from the first three corners
 *
 * @param q quad
 * @return normal, zero when degenerate
 */
Vector3 quad_normal(const quad_t *q);

#endif // QUAD_H
