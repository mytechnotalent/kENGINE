/**
 * @file fit.c
 * @brief Integer scaling and snapping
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

#include "fit.h"
#include <math.h>

/**
 * @brief Largest whole scale fitting both axes, at least 1
 *
 * @param sw source width
 * @param sh source height
 * @param dw destination width
 * @param dh destination height
 * @return scale
 */
static int min_scale(int sw, int sh, int dw, int dh) {
  int sx = dw / sw, sy = dh / sh;
  int s = sx < sy ? sx : sy;
  return s < 1 ? 1 : s;
}

fit_t fit_integer(int sw, int sh, int dw, int dh) {
  if (sw <= 0 || sh <= 0 || dw <= 0 || dh <= 0)
    return (fit_t){1, 0, 0, 0, 0};
  int scale = min_scale(sw, sh, dw, dh);
  int w = sw * scale, h = sh * scale;
  return (fit_t){scale, w, h, (dw - w) / 2, (dh - h) / 2};
}

Vector2 snap_to_grid(Vector2 p, float scale) {
  float s = scale > 0.0f ? scale : 1.0f;
  return (Vector2){floorf(p.x / s + 0.5f) * s, floorf(p.y / s + 0.5f) * s};
}
