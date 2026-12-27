/**
 * @file billboard.c
 * @brief Camera-facing quad math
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

#include "billboard.h"
#include "raymath.h"
#include <math.h>

// Below this length a direction counts as zero.
#define TINY 0.0001f

/**
 * @brief One corner of the quad
 *
 * @param at center
 * @param r right axis
 * @param u up axis
 * @param h half size
 * @param sr right sign
 * @param su up sign
 * @return corner position
 */
static Vector3 corner(Vector3 at, Vector3 r, Vector3 u, float h, float sr,
                      float su) {
  return Vector3Add(
      at, Vector3Add(Vector3Scale(r, sr * h), Vector3Scale(u, su * h)));
}

/**
 * @brief Unit direction from the eye to the center
 *
 * @param eye camera position
 * @param at quad center
 * @return direction, -z when both are the same point
 */
static Vector3 quad_forward(Vector3 eye, Vector3 at) {
  Vector3 f = Vector3Subtract(at, eye);
  return Vector3Length(f) < TINY ? (Vector3){0, 0, -1} : Vector3Normalize(f);
}

/**
 * @brief Horizontal unit direction to the right of a view direction
 *
 * @param f unit view direction
 * @return right, +x when the view is vertical
 */
static Vector3 quad_right(Vector3 f) {
  Vector3 r = Vector3CrossProduct(f, (Vector3){0, 1, 0});
  return Vector3Length(r) < TINY ? (Vector3){1, 0, 0} : Vector3Normalize(r);
}

quad_t billboard_quad(Vector3 eye, Vector3 at, float size) {
  Vector3 f = quad_forward(eye, at), r = quad_right(f);
  Vector3 u = Vector3CrossProduct(r, f);
  float h = size / 2.0f;
  return (quad_t){{corner(at, r, u, h, -1, -1), corner(at, r, u, h, 1, -1),
                   corner(at, r, u, h, 1, 1), corner(at, r, u, h, -1, 1)}};
}

Vector3 billboard_center(Vector3 feet, float size) {
  return (Vector3){feet.x, feet.y + size / 2.0f, feet.z};
}

Rectangle billboard_frame(int frame, int columns, int fw, int fh) {
  return (Rectangle){(float)(frame % columns * fw),
                     (float)(frame / columns * fh), (float)fw, (float)fh};
}

int billboard_rotation(Vector3 eye, Vector3 at, int rotations) {
  if (rotations <= 0)
    return 0;
  float turn = atan2f(eye.x - at.x, eye.z - at.z) / (2.0f * PI);
  int i = (int)roundf(turn * (float)rotations);
  return ((i % rotations) + rotations) % rotations;
}
