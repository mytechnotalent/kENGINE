/**
 * @file sprites.h
 * @brief Header for the billboard list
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

#ifndef SPRITES_H
#define SPRITES_H

#include "raylib.h"
#include <stdbool.h>

// Maximum sprites.
#define SPRITES_MAX 128

/**
 * @brief One billboard
 */
typedef struct {
  Vector3 pos; // World position.
  float size;  // Width and height in world units.
  Color color; // Tint.
  float dist2; // Squared distance, filled by sprites_update_dist.
} sprite_t;

/**
 * @brief A list of billboards
 */
typedef struct {
  sprite_t items[SPRITES_MAX]; // Sprites.
  int count;                   // Used.
} sprites_t;

/**
 * @brief Empty the list
 *
 * @param s sprites
 * @return none
 */
void sprites_init(sprites_t *s);

/**
 * @brief Append a sprite
 *
 * @param s sprites
 * @param item sprite
 * @return false when full
 */
bool sprites_add(sprites_t *s, sprite_t item);

/**
 * @brief Compute the squared distance of every sprite to an eye
 *
 * @param s sprites
 * @param eye camera position
 * @return none
 */
void sprites_update_dist(sprites_t *s, Vector3 eye);

/**
 * @brief Sort far to near, keeping ties in insertion order
 *
 * @param s sprites
 * @return none
 */
void sprites_sort(sprites_t *s);

/**
 * @brief Whether a sprite is in front of the camera
 *
 * @param s sprite
 * @param eye camera position
 * @param forward unit view direction
 * @return true when strictly in front
 */
bool sprites_in_front(const sprite_t *s, Vector3 eye, Vector3 forward);

#endif // SPRITES_H
