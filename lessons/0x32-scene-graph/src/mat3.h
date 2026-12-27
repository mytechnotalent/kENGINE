/**
 * @file mat3.h
 * @brief Header for 3x3 2D transform matrices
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

#ifndef MAT3_H
#define MAT3_H

#include "raylib.h"

/**
 * @brief A 3x3 matrix for 2D affine transforms
 */
typedef struct {
  float m[3][3]; // Rows, then columns.
} mat3_t;

/**
 * @brief The identity matrix, which changes nothing
 *
 * @param none
 * @return identity
 */
mat3_t mat3_identity(void);

/**
 * @brief A translation matrix
 *
 * @param x horizontal offset
 * @param y vertical offset
 * @return translation
 */
mat3_t mat3_translate(float x, float y);

/**
 * @brief A scaling matrix
 *
 * @param x horizontal factor
 * @param y vertical factor
 * @return scaling
 */
mat3_t mat3_scale(float x, float y);

/**
 * @brief A rotation matrix
 *
 * @param radians angle, positive turns clockwise on a y-down screen
 * @return rotation
 */
mat3_t mat3_rotate(float radians);

/**
 * @brief Multiply two matrices, applying b first and then a
 *
 * @param a left matrix
 * @param b right matrix
 * @return product a * b
 */
mat3_t mat3_mul(mat3_t a, mat3_t b);

/**
 * @brief Transform a point
 *
 * @param m matrix
 * @param v point
 * @return transformed point
 */
Vector2 mat3_apply(mat3_t m, Vector2 v);

#endif // MAT3_H
