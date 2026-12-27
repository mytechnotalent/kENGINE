/**
 * @file packer.h
 * @brief Header for the shelf atlas packer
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

#ifndef PACKER_H
#define PACKER_H

#include <stdbool.h>

// Maximum rectangles in one atlas.
#define PACK_MAX 128

/**
 * @brief One rectangle placed in the atlas
 */
typedef struct {
  int id;   // Caller's id.
  int x, y; // Top-left corner.
  int w, h; // Size in pixels.
} packed_t;

/**
 * @brief Shelf-packing state for one atlas
 */
typedef struct {
  int width, height;        // Atlas size.
  int shelf_y;              // Top of the current shelf.
  int shelf_h;              // Height of the current shelf.
  int cursor_x;             // Next free x on the shelf.
  int used;                 // Area used in pixels.
  int count;                // Rectangles placed.
  packed_t items[PACK_MAX]; // Placed rectangles.
} packer_t;

/**
 * @brief Start an empty atlas
 *
 * @param p packer
 * @param width atlas width
 * @param height atlas height
 * @return none
 */
void packer_init(packer_t *p, int width, int height);

/**
 * @brief Place one rectangle on the next fitting shelf position
 *
 * @param p packer
 * @param id caller's id
 * @param w width in pixels
 * @param h height in pixels
 * @param pad gap after the rectangle
 * @return false when it does not fit
 */
bool packer_add(packer_t *p, int id, int w, int h, int pad);

/**
 * @brief Area used by placed rectangles
 *
 * @param p packer
 * @return pixels
 */
int packer_used(const packer_t *p);

#endif // PACKER_H
