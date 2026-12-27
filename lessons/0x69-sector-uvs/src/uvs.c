/**
 * @file uvs.c
 * @brief World-aligned wall and flat UVs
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

#include "uvs.h"
#include "raymath.h"

float wall_v(const wuv_t *w, float height) {
  return height / w->scale + w->offset.y;
}

void wall_uvs(Vector2 *uv, const wuv_t *w) {
  float len = Vector2Distance(w->a, w->b) / w->scale;
  float vb = wall_v(w, w->bottom), vt = wall_v(w, w->top);
  uv[0] = (Vector2){w->offset.x, vb}, uv[1] = (Vector2){w->offset.x + len, vb};
  uv[2] = (Vector2){w->offset.x + len, vt}, uv[3] = (Vector2){w->offset.x, vt};
}

Vector2 flat_uv(Vector2 p, float scale, Vector2 offset) {
  return (Vector2){p.x / scale + offset.x, p.y / scale + offset.y};
}
