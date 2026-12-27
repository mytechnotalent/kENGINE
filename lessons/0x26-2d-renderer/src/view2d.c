/**
 * @file view2d.c
 * @brief The 2D camera transform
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

#include "view2d.h"

Vector2 view2d_to_screen(const view2d_t *v, Vector2 world, Vector2 center) {
  return (Vector2){center.x + (world.x - v->target.x) * v->zoom,
                   center.y + (world.y - v->target.y) * v->zoom};
}

Vector2 view2d_to_world(const view2d_t *v, Vector2 screen, Vector2 center) {
  return (Vector2){v->target.x + (screen.x - center.x) / v->zoom,
                   v->target.y + (screen.y - center.y) / v->zoom};
}

float view2d_clamp_zoom(float zoom, float min, float max) {
  return zoom < min ? min : (zoom > max ? max : zoom);
}
