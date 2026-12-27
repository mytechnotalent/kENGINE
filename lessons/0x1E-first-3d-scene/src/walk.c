/**
 * @file walk.c
 * @brief Walking direction from a camera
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

#include "walk.h"
#include "raymath.h"

/**
 * @brief Forward direction flattened onto the floor
 *
 * @param c camera
 * @return unit direction
 */
static Vector3 flat_forward(const cam_t *c) {
  Vector3 f = cam_forward(c);
  f.y = 0.0f;
  return Vector3Normalize(f);
}

Vector2 walk_delta(const cam_t *c, float forward, float strafe,
                   float distance) {
  Vector3 f = flat_forward(c), r = cam_right(c);
  Vector2 d = {f.x * forward + r.x * strafe, f.z * forward + r.z * strafe};
  return Vector2Scale(Vector2Normalize(d), distance);
}
