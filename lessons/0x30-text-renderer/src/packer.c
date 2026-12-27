/**
 * @file packer.c
 * @brief The shelf atlas packer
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

#include "packer.h"

void packer_init(packer_t *p, int width, int height) {
  p->width = width, p->height = height;
  p->shelf_y = 0, p->shelf_h = 0, p->cursor_x = 0;
  p->used = 0, p->count = 0;
}

/**
 * @brief Start a new shelf below the current one
 *
 * @param p packer
 * @return none
 */
static void next_shelf(packer_t *p) {
  p->shelf_y += p->shelf_h;
  p->cursor_x = 0;
  p->shelf_h = 0;
}

/**
 * @brief Make space for a rectangle on this or the next shelf
 *
 * @param p packer
 * @param w width
 * @param h height
 * @return true when it fits vertically
 */
static bool make_room(packer_t *p, int w, int h) {
  bool wrap = p->cursor_x + w > p->width;
  int y = wrap ? p->shelf_y + p->shelf_h : p->shelf_y;
  bool fits = y + h <= p->height;
  if (wrap && fits)
    next_shelf(p);
  return fits;
}

/**
 * @brief Store a rectangle at the cursor and advance it
 *
 * @param p packer
 * @param id caller's id
 * @param w width
 * @param h height
 * @param pad gap after it
 * @return none
 */
static void place(packer_t *p, int id, int w, int h, int pad) {
  packed_t *g = &p->items[p->count++];
  g->id = id, g->x = p->cursor_x, g->y = p->shelf_y;
  g->w = w, g->h = h;
  p->cursor_x += w + pad;
  p->shelf_h = p->shelf_h > h + pad ? p->shelf_h : h + pad;
  p->used += w * h;
}

bool packer_add(packer_t *p, int id, int w, int h, int pad) {
  if (w <= 0 || h <= 0 || w > p->width || h > p->height || p->count >= PACK_MAX)
    return false;
  if (!make_room(p, w, h))
    return false;
  place(p, id, w, h, pad);
  return true;
}

int packer_used(const packer_t *p) { return p->used; }
