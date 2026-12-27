/**
 * @file project.c
 * @brief World-to-screen projection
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

#include "project.h"
#include "raymath.h"
#include <math.h>

/**
 * @brief Camera axes and vertical tangent
 */
typedef struct {
  Vector3 right; // Right axis.
  Vector3 up;    // Up axis.
  float ty;      // tan(fovy / 2).
} view_t;

/**
 * @brief Build the view axes
 *
 * @param forward unit view direction
 * @param fovy vertical field of view in degrees
 * @return axes
 */
static view_t view_make(Vector3 forward, float fovy) {
  view_t v;
  v.right = Vector3Normalize(Vector3CrossProduct(forward, (Vector3){0, 1, 0}));
  v.up = Vector3CrossProduct(v.right, forward);
  v.ty = tanf(fovy * DEG2RAD * 0.5f);
  return v;
}

/**
 * @brief Normalized device coordinates of an offset
 *
 * @param d offset from the eye
 * @param depth distance along forward
 * @param v axes
 * @param aspect width divided by height
 * @return ndc, -1..1
 */
static Vector2 ndc(Vector3 d, float depth, const view_t *v, float aspect) {
  float nx = Vector3DotProduct(d, v->right) / (depth * v->ty * aspect);
  float ny = Vector3DotProduct(d, v->up) / (depth * v->ty);
  return (Vector2){nx, ny};
}

/**
 * @brief NDC to pixels, y flipped
 *
 * @param p ndc
 * @param size screen size
 * @return pixels
 */
static Vector2 to_screen(Vector2 p, Vector2 size) {
  return (Vector2){(p.x + 1.0f) * 0.5f * size.x, (1.0f - p.y) * 0.5f * size.y};
}

/**
 * @brief World point to screen pixels
 *
 * @param rel world point relative to the eye
 * @param forward view direction
 * @param fovy vertical field of view in degrees
 * @param depth distance along forward
 * @param size screen size
 *
 * @return screen point
 */
static Vector2 screen_point(Vector3 rel, Vector3 forward, float fovy,
                            float depth, Vector2 size) {
  view_t v = view_make(forward, fovy);
  Vector2 p = ndc(rel, depth, &v, size.x / size.y);
  return to_screen(p, size);
}

projected_t project_point(Vector3 world, Vector3 eye, Vector3 forward,
                          float fovy, Vector2 size) {
  Vector3 rel = Vector3Subtract(world, eye);
  float depth = Vector3DotProduct(rel, forward);
  if (depth <= 0.0001f)
    return (projected_t){{0, 0}, false};
  return (projected_t){screen_point(rel, forward, fovy, depth, size), true};
}
