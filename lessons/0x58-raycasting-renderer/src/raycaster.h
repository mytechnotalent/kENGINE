/**
 * @file raycaster.h
 * @brief Header for the grid raycast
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

#ifndef RAYCASTER_H
#define RAYCASTER_H

#include "raylib.h"
#include <stdbool.h>

/**
 * @brief A grid map, '#' solid
 */
typedef struct {
  int width;               // Columns.
  int height;              // Rows.
  const char *const *rows; // Row strings.
} mapgrid_t;

/**
 * @brief One wall hit
 */
typedef struct {
  float dist; // Distance along the ray, in direction units.
  float tex;  // Texture x in 0..1.
  int x, y;   // Cell hit.
  int side;   // 0 for an x wall, 1 for a y wall.
  bool hit;   // False when the ray reached the limit.
} hit_t;

/**
 * @brief Cast one ray through the grid
 *
 * Outside the map counts as solid.
 *
 * @param g map
 * @param origin ray start, in map units
 * @param dir direction; the distance counts lengths of this vector
 * @param max maximum distance
 * @return hit information
 */
hit_t cast_ray(const mapgrid_t *g, Vector2 origin, Vector2 dir, float max);

/**
 * @brief Direction of the ray through one screen column
 *
 * @param forward unit view direction
 * @param x column, plus 0.5 for its center
 * @param width screen width in pixels
 * @param tan_half tangent of half the field of view
 * @return direction with length 1 along the view axis
 */
Vector2 column_ray(Vector2 forward, float x, float width, float tan_half);

/**
 * @brief Screen size of an object
 *
 * @param size height in map units
 * @param dist distance along the view axis
 * @param width screen width in pixels
 * @param tan_half tangent of half the field of view
 * @return size in pixels
 */
float project_size(float size, float dist, float width, float tan_half);

/**
 * @brief Whether a position is inside a wall
 *
 * @param g map
 * @param p position in map units
 * @return true in solid cells and outside the map
 */
bool map_blocked(const mapgrid_t *g, Vector2 p);

/**
 * @brief Move along both axes, one after the other, and stop at walls
 *
 * @param g map
 * @param p start position
 * @param step wanted movement
 * @return new position
 */
Vector2 map_slide(const mapgrid_t *g, Vector2 p, Vector2 step);

#endif // RAYCASTER_H
