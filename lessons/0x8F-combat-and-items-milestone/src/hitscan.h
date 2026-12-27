/**
 * @file hitscan.h
 * @brief Header for hitscan rays against boxes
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

#ifndef HITSCAN_H
#define HITSCAN_H

#include "raylib.h"
#include <stdbool.h>

/**
 * @brief An axis-aligned box with an identity
 */
typedef struct {
  Vector3 min; // Low corner.
  Vector3 max; // High corner.
  int id;      // What it is.
} hs_box_t;

/**
 * @brief The nearest thing a ray hit
 */
typedef struct {
  bool hit;  // False when nothing was hit.
  float t;   // Distance along the ray in direction units.
  int id;    // Box id.
  Vector3 p; // Hit position.
} hs_hit_t;

/**
 * @brief Cast a ray against boxes and keep the nearest hit
 *
 * A ray parallel to an axis only hits a box whose slab contains it, an
 * origin inside a box hits at zero, and boxes beyond the limit are
 * ignored.
 *
 * @param boxes boxes
 * @param count number of boxes
 * @param o origin
 * @param d direction, need not be unit
 * @param max maximum distance in direction units
 * @return hit, with hit.hit false when nothing was hit
 */
hs_hit_t hs_cast(const hs_box_t *boxes, int count, Vector3 o, Vector3 d,
                 float max);

#endif // HITSCAN_H
