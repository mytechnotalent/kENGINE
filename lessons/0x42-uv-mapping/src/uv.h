/**
 * @file uv.h
 * @brief Header for UV projection helpers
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

#ifndef UV_H
#define UV_H

#include "raylib.h"

/**
 * @brief Project a world point onto the xz plane
 *
 * @param p world point
 * @param scale world units per texture repeat
 * @return texture coordinate
 */
Vector2 uv_world_xz(Vector3 p, float scale);

/**
 * @brief Project a world point onto the xy plane, v growing downward
 *
 * @param p world point
 * @param scale world units per texture repeat
 * @return texture coordinate
 */
Vector2 uv_world_xy(Vector3 p, float scale);

/**
 * @brief Project a world point onto the zy plane, v growing downward
 *
 * @param p world point
 * @param scale world units per texture repeat
 * @return texture coordinate
 */
Vector2 uv_world_zy(Vector3 p, float scale);

/**
 * @brief Remap a tiling UV into one atlas cell
 *
 * @param uv tiling coordinate, any range
 * @param cell cell rectangle inside the atlas
 * @return texture coordinate inside the cell
 */
Vector2 uv_atlas(Vector2 uv, Rectangle cell);

/**
 * @brief Texture pixels per world unit
 *
 * @param texture_px texture size in pixels
 * @param scale world units per texture repeat
 * @return texels per world unit
 */
float uv_density(float texture_px, float scale);

#endif // UV_H
