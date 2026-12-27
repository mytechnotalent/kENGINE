/**
 * @file bsprites.h
 * @brief Header for billboards in the raycaster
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

#ifndef BSPRITES_H
#define BSPRITES_H

#include "raylib.h"
#include <stdbool.h>

// Maximum billboards.
#define BILL_MAX 64

/**
 * @brief Tan of half the field of view, matching 0x58's 60 degrees.
 */
#define FOV_TAN 0.577350f

/**
 * @brief One billboard
 */
typedef struct {
  Vector2 pos; // World position.
  float size;  // World size in map units.
  float dist;  // Filled by the sorter.
  Color color; // Fill.
} billboard_t;

/**
 * @brief Where a billboard lands on screen
 */
typedef struct {
  float x;      // Center column.
  float y;      // Center row, so that the bottom rests on the floor.
  float height; // Screen height in pixels.
  float dist;   // Distance along the view axis.
  bool visible; // False when behind the eye.
} projected_t;

/**
 * @brief Project a billboard into the raycaster's screen
 *
 * @param pos world position
 * @param eye camera position
 * @param forward unit view direction
 * @param size world size in map units; walls are 1 unit tall
 * @param screen_w screen width in pixels
 * @param screen_h screen height in pixels
 * @return screen placement
 */
projected_t project_billboard(Vector2 pos, Vector2 eye, Vector2 forward,
                              float size, float screen_w, float screen_h);

/**
 * @brief Sort billboards far to near and fill their distances
 *
 * @param items billboards
 * @param n count
 * @param eye camera position
 * @param forward unit view direction
 * @return none
 */
void sort_billboards(billboard_t *items, int n, Vector2 eye, Vector2 forward);

/**
 * @brief Whether a sprite column is in front of the wall depth
 *
 * @param depth per-column wall distance
 * @param column column index
 * @param sprite_dist sprite distance along the view axis
 * @return true when the sprite is nearer than the wall
 */
bool column_visible(const float *depth, int column, float sprite_dist);

#endif // BSPRITES_H
