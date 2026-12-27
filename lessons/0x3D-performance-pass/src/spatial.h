/**
 * @file spatial.h
 * @brief Header for the spatial hash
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

#ifndef SPATIAL_H
#define SPATIAL_H

#include "raylib.h"
#include <stdbool.h>

// Maximum stored items: 3000 here, 1024 in Lesson 0x33.
#define SPATIAL_MAX 3000
// Number of hash buckets, a power of two.
#define SPATIAL_CELLS 256
// Bucket index mask.
#define SPATIAL_MASK (SPATIAL_CELLS - 1)
// Size of one hash cell in world units.
#define SPATIAL_CELL 32.0f

/**
 * @brief Hash buckets with chained items
 */
typedef struct {
  int head[SPATIAL_CELLS];  // First item per bucket, -1 when empty.
  int next[SPATIAL_MAX];    // Next item in the bucket, -1 at the end.
  int id[SPATIAL_MAX];      // Caller id per item.
  Vector2 pos[SPATIAL_MAX]; // Position per item.
  int stamp[SPATIAL_MAX];   // Last query that saw each item.
  int query;                // Query counter.
  int count;                // Items stored.
} spatial_t;

/**
 * @brief Empty the hash
 *
 * @param s hash
 * @return none
 */
void spatial_init(spatial_t *s);

/**
 * @brief Drop every item but keep the structure
 *
 * @param s hash
 * @return none
 */
void spatial_clear(spatial_t *s);

/**
 * @brief Store one item
 *
 * @param s hash
 * @param id caller id
 * @param pos world position
 * @return false when full
 */
bool spatial_insert(spatial_t *s, int id, Vector2 pos);

/**
 * @brief Collect items within a radius
 *
 * @param s hash
 * @param pos query center
 * @param radius search radius in world units
 * @param out receives the ids
 * @param max capacity of out
 * @return number of ids written
 */
int spatial_query(spatial_t *s, Vector2 pos, float radius, int *out, int max);

#endif // SPATIAL_H
