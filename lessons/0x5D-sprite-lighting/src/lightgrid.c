/**
 * @file lightgrid.c
 * @brief The light grid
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

#include "lightgrid.h"
#include "raymath.h"
#include <math.h>

/**
 * @brief Interpolate two values
 *
 * @param a start
 * @param b end
 * @param t amount
 * @return interpolated value
 */
static float lerp(float a, float b, float t) { return a + (b - a) * t; }

unsigned char light_cell(const lightgrid_t *g, int x, int y) {
  x = Clamp(x, 0, g->width - 1), y = Clamp(y, 0, g->height - 1);
  return g->levels[y * g->width + x];
}

/**
 * @brief Bilinear mix of the four cells around a corner
 *
 * @param g grid
 * @param x left column
 * @param y top row
 * @param fx fraction across
 * @param fy fraction down
 * @return level
 */
static float corner_mix(const lightgrid_t *g, int x, int y, float fx,
                        float fy) {
  float a =
      lerp((float)light_cell(g, x, y), (float)light_cell(g, x + 1, y), fx);
  float b = lerp((float)light_cell(g, x, y + 1),
                 (float)light_cell(g, x + 1, y + 1), fx);
  return lerp(a, b, fy);
}

float light_bilinear(const lightgrid_t *g, Vector2 p) {
  float px = Clamp(p.x - 0.5f, 0.0f, (float)(g->width - 1));
  float py = Clamp(p.y - 0.5f, 0.0f, (float)(g->height - 1));
  int x = (int)floorf(px), y = (int)floorf(py);
  return corner_mix(g, x, y, px - (float)x, py - (float)y);
}

/**
 * @brief Scale one channel
 *
 * @param v channel
 * @param k multiplier
 * @return clamped channel
 */
static unsigned char channel(unsigned char v, float k) {
  float f = (float)v * k;
  return (unsigned char)(f < 0.0f ? 0.0f : (f > 255.0f ? 255.0f : f));
}

Color light_tint(Color base, float level) {
  float k = Clamp(level, 0.0f, 255.0f) / 255.0f;
  return (Color){channel(base.r, k), channel(base.g, k), channel(base.b, k),
                 base.a};
}
