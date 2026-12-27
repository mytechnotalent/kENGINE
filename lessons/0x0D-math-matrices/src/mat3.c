/**
 * @file mat3.c
 * @brief 3x3 2D transform matrices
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

#include "mat3.h"
#include "raylib.h"
#include <math.h>

mat3_t mat3_identity(void) {
  return (mat3_t){{{1.0f, 0.0f, 0.0f}, {0.0f, 1.0f, 0.0f}, {0.0f, 0.0f, 1.0f}}};
}

mat3_t mat3_translate(float x, float y) {
  return (mat3_t){{{1.0f, 0.0f, x}, {0.0f, 1.0f, y}, {0.0f, 0.0f, 1.0f}}};
}

mat3_t mat3_scale(float x, float y) {
  return (mat3_t){{{x, 0.0f, 0.0f}, {0.0f, y, 0.0f}, {0.0f, 0.0f, 1.0f}}};
}

mat3_t mat3_rotate(float radians) {
  float c = cosf(radians), s = sinf(radians);
  return (mat3_t){{{c, -s, 0.0f}, {s, c, 0.0f}, {0.0f, 0.0f, 1.0f}}};
}

mat3_t mat3_mul(mat3_t a, mat3_t b) {
  mat3_t out = {{{0.0f}}};
  for (int r = 0; r < 3; ++r)
    for (int c = 0; c < 3; ++c)
      for (int k = 0; k < 3; ++k)
        out.m[r][c] += a.m[r][k] * b.m[k][c];
  return out;
}

Vector2 mat3_apply(mat3_t m, Vector2 v) {
  return (Vector2){m.m[0][0] * v.x + m.m[0][1] * v.y + m.m[0][2],
                   m.m[1][0] * v.x + m.m[1][1] * v.y + m.m[1][2]};
}
