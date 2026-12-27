/**
 * @file uv.c
 * @brief UV projection helpers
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

#include "uv.h"
#include <math.h>

Vector2 uv_world_xz(Vector3 p, float scale) {
  return (Vector2){p.x / scale, p.z / scale};
}

Vector2 uv_world_xy(Vector3 p, float scale) {
  return (Vector2){p.x / scale, -p.y / scale};
}

Vector2 uv_world_zy(Vector3 p, float scale) {
  return (Vector2){p.z / scale, -p.y / scale};
}

Vector2 uv_atlas(Vector2 uv, Rectangle cell) {
  float x = uv.x - floorf(uv.x), y = uv.y - floorf(uv.y);
  return (Vector2){cell.x + x * cell.width, cell.y + y * cell.height};
}

float uv_density(float texture_px, float scale) { return texture_px / scale; }
