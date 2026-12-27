/**
 * @file rlist.h
 * @brief Header for the sorted sprite list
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

#ifndef RLIST_H
#define RLIST_H

#include "raylib.h"
#include <stdbool.h>

// Maximum sprites per frame.
#define RLIST_MAX 256

/**
 * @brief One drawable rectangle
 */
typedef struct {
  Rectangle rect; // Destination in world units.
  Color color;    // Fill color.
  int layer;      // Draw order, lower first.
} sprite_t;

/**
 * @brief Sprites collected for one frame
 */
typedef struct {
  sprite_t items[RLIST_MAX]; // Sprites in push order.
  int count;                 // Number pushed.
} rlist_t;

/**
 * @brief Empty the list
 *
 * @param l list
 * @return none
 */
void rlist_init(rlist_t *l);

/**
 * @brief Append a sprite
 *
 * @param l list
 * @param s sprite
 * @return false when full
 */
bool rlist_push(rlist_t *l, sprite_t s);

/**
 * @brief Sort by layer, keeping push order inside a layer
 *
 * @param l list
 * @return none
 */
void rlist_sort(rlist_t *l);

/**
 * @brief Sprite at an index
 *
 * @param l list
 * @param i index
 * @return sprite, or NULL when out of range
 */
const sprite_t *rlist_at(const rlist_t *l, int i);

/**
 * @brief Number of sprites
 *
 * @param l list
 * @return count
 */
int rlist_count(const rlist_t *l);

#endif // RLIST_H
