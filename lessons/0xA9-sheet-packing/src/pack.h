/**
 * @file pack.h
 * @brief A shelf packer for sprite atlases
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

#ifndef PACK_H
#define PACK_H

#include <stdbool.h>

// Maximum packed rectangles.
#define PACK_MAX 16
// Empty pixels kept to the right of and below every rectangle.
#define PACK_PAD 1

/**
 * @brief A packed rectangle
 */
typedef struct {
  int x; // Left.
  int y; // Top.
  int w; // Width.
  int h; // Height.
} pack_rect_t;

/**
 * @brief A shelf packer
 */
typedef struct {
  int w;                       // Atlas width.
  int h;                       // Atlas height.
  pack_rect_t rects[PACK_MAX]; // Packed rectangles.
  int count;                   // Number packed.
  int x;                       // Current x.
  int y;                       // Current y.
  int row_h;                   // Current row height.
} packer_t;

/**
 * @brief Start an empty packer
 *
 * @param p packer
 * @param w atlas width
 * @param h atlas height
 * @return none
 */
void packer_init(packer_t *p, int w, int h);

/**
 * @brief Pack a rectangle
 *
 * @param p packer
 * @param w width
 * @param h height
 * @return true when it fits
 */
bool packer_add(packer_t *p, int w, int h);

/**
 * @brief Number packed
 *
 * @param p packer
 * @return count
 */
int packer_count(const packer_t *p);

/**
 * @brief Packed rectangle at an index
 *
 * @param p packer
 * @param i index
 * @return rectangle, or zero when out of range
 */
pack_rect_t packer_rect(const packer_t *p, int i);

#endif // PACK_H
