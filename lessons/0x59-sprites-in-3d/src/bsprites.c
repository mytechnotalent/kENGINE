/**
 * @file bsprites.c
 * @brief Billboards in the raycaster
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

#include "bsprites.h"
#include "raycaster.h"
#include "raymath.h"

/**
 * @brief Distance of a point along the view axis
 *
 * @param pos world position
 * @param eye camera position
 * @param forward unit view direction
 * @return depth
 */
static float depth_of(Vector2 pos, Vector2 eye, Vector2 forward) {
  return Vector2DotProduct(Vector2Subtract(pos, eye), forward);
}

/**
 * @brief Screen column of a point
 *
 * @param pos world position
 * @param eye camera position
 * @param forward unit view direction
 * @param w screen width
 * @return column in pixels
 */
static float column_at(Vector2 pos, Vector2 eye, Vector2 forward, float w) {
  Vector2 right = {-forward.y, forward.x};
  float side = Vector2DotProduct(Vector2Subtract(pos, eye), right);
  return w * 0.5f + side / depth_of(pos, eye, forward) * (w * 0.5f) / FOV_TAN;
}

/**
 * @brief Turn a depth and a column into a full screen placement
 *
 * @param x center column
 * @param depth distance along the view axis
 * @param size world size
 * @param screen screen size in pixels
 * @return placement with the foot on the floor
 */
static projected_t place(float x, float depth, float size, Vector2 screen) {
  float unit = project_size(1.0f, depth, screen.x, FOV_TAN);
  float y = screen.y * 0.5f + (0.5f - size * 0.5f) * unit;
  return (projected_t){x, y, size * unit, depth, true};
}

projected_t project_billboard(Vector2 pos, Vector2 eye, Vector2 forward,
                              float size, float screen_w, float screen_h) {
  float depth = depth_of(pos, eye, forward);
  if (depth <= 0.05f)
    return (projected_t){0, 0, 0, depth, false};
  return place(column_at(pos, eye, forward, screen_w), depth, size,
               (Vector2){screen_w, screen_h});
}

/**
 * @brief Move one billboard into its sorted place, far first
 *
 * @param items billboards
 * @param i index to insert
 * @return none
 */
static void insert(billboard_t *items, int i) {
  billboard_t key = items[i];
  int j = i - 1;
  while (j >= 0 && items[j].dist < key.dist)
    items[j + 1] = items[j], --j;
  items[j + 1] = key;
}

void sort_billboards(billboard_t *items, int n, Vector2 eye, Vector2 forward) {
  for (int i = 0; i < n; ++i)
    items[i].dist = depth_of(items[i].pos, eye, forward);
  for (int i = 1; i < n; ++i)
    insert(items, i);
}

bool column_visible(const float *depth, int column, float sprite_dist) {
  return sprite_dist < depth[column];
}
