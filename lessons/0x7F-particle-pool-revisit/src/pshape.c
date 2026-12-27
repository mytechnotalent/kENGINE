/**
 * @file pshape.c
 * @brief Particle draw geometry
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

#include "pshape.h"
#include "raymath.h"

/**
 * @brief Unit vector, or zero for a zero input
 *
 * @param v vector
 * @return unit vector
 */
static Vector2 unit(Vector2 v) {
  float len = Vector2Length(v);
  return len > 0.0001f ? Vector2Scale(v, 1.0f / len) : (Vector2){0};
}

/**
 * @brief Clamp a value to 0..1
 *
 * @param v value
 * @return clamped value
 */
static float clamp01(float v) {
  return v < 0.0f ? 0.0f : (v > 1.0f ? 1.0f : v);
}

/**
 * @brief Geometry for a motion streak
 *
 * @param pos head
 * @param vel velocity
 * @param size base size
 * @param a alpha
 * @return geometry
 */
static pdraw_t streak(Vector2 pos, Vector2 vel, float size, float a) {
  Vector2 tail = Vector2Subtract(pos, Vector2Scale(unit(vel), size * 2.0f));
  return (pdraw_t){pos, tail, size * 0.5f, a};
}

pdraw_t shape_of(pshape_t kind, Vector2 pos, Vector2 vel, float size,
                 float life) {
  float a = clamp01(life);
  if (kind == PS_STREAK)
    return streak(pos, vel, size, a);
  float radius = kind == PS_RING ? size * (1.0f - a) : size;
  return (pdraw_t){pos, pos, radius, a};
}
