/**
 * @file quad.c
 * @brief Wall and floor quads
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

#include "quad.h"
#include "raymath.h"

/**
 * @brief Fill the wall corners
 *
 * @param c corners
 * @param a first floor point
 * @param b second floor point
 * @param h height
 * @return none
 */
static void wall_corners(Vector3 *c, Vector2 a, Vector2 b, float h) {
  c[0] = (Vector3){a.x, 0, a.y}, c[1] = (Vector3){b.x, 0, b.y};
  c[2] = (Vector3){b.x, h, b.y}, c[3] = (Vector3){a.x, h, a.y};
}

/**
 * @brief Fill the wall texture coordinates
 *
 * @param uv coordinates
 * @param len horizontal repeats
 * @param v vertical repeats
 * @return none
 */
static void wall_uvs(Vector2 *uv, float len, float v) {
  uv[0] = (Vector2){0, v}, uv[1] = (Vector2){len, v};
  uv[2] = (Vector2){len, 0}, uv[3] = (Vector2){0, 0};
}

quad_t quad_wall(Vector2 a, Vector2 b, float height, float tex_scale) {
  quad_t q;
  wall_corners(q.corners, a, b, height);
  wall_uvs(q.uvs, Vector2Distance(a, b) / tex_scale, height / tex_scale);
  return q;
}

/**
 * @brief Fill the floor corners, counter-clockwise seen from above
 *
 * @param c corners
 * @param r rectangle
 * @param y height
 * @return none
 */
static void floor_corners(Vector3 *c, Rectangle r, float y) {
  c[0] = (Vector3){r.x, y, r.y}, c[1] = (Vector3){r.x, y, r.y + r.height};
  c[2] = (Vector3){r.x + r.width, y, r.y + r.height};
  c[3] = (Vector3){r.x + r.width, y, r.y};
}

/**
 * @brief Fill the floor texture coordinates
 *
 * @param uv coordinates
 * @param r rectangle
 * @param tex_scale world units per repeat
 * @return none
 */
static void floor_uvs(Vector2 *uv, Rectangle r, float tex_scale) {
  float u = r.width / tex_scale, v = r.height / tex_scale;
  uv[0] = (Vector2){0, 0}, uv[1] = (Vector2){0, v};
  uv[2] = (Vector2){u, v}, uv[3] = (Vector2){u, 0};
}

quad_t quad_floor(Rectangle r, float y, float tex_scale) {
  quad_t q;
  floor_corners(q.corners, r, y);
  floor_uvs(q.uvs, r, tex_scale);
  return q;
}

Vector3 quad_normal(const quad_t *q) {
  Vector3 e1 = Vector3Subtract(q->corners[1], q->corners[0]);
  Vector3 e2 = Vector3Subtract(q->corners[2], q->corners[0]);
  Vector3 n = Vector3CrossProduct(e1, e2);
  float len = Vector3Length(n);
  return len > 0.0001f ? Vector3Scale(n, 1.0f / len) : (Vector3){0};
}
