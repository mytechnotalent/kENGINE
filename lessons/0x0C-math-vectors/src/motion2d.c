/**
 * @file motion2d.c
 * @brief 2D vector motion helpers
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

#include "motion2d.h"
#include "raylib.h"
#include "raymath.h"

motion_t motion_split(Vector2 v) {
  float len = Vector2Length(v);
  if (len < MOTION_EPSILON)
    return (motion_t){{0.0f, 0.0f}, 0.0f};
  return (motion_t){Vector2Scale(v, 1.0f / len), len};
}

Vector2 motion_seek(Vector2 pos, Vector2 target, float distance) {
  motion_t m = motion_split(Vector2Subtract(target, pos));
  float step = m.length < distance ? m.length : distance;
  return Vector2Add(pos, Vector2Scale(m.dir, step));
}

float motion_dot(Vector2 a, Vector2 b) { return a.x * b.x + a.y * b.y; }

bool motion_in_cone(Vector2 facing, Vector2 offset, float cos_half_angle) {
  motion_t f = motion_split(facing);
  motion_t o = motion_split(offset);
  if (f.length == 0.0f || o.length == 0.0f)
    return false;
  return motion_dot(f.dir, o.dir) >= cos_half_angle;
}
