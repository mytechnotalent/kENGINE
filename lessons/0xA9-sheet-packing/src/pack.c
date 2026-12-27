/**
 * @file pack.c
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

#include "pack.h"

void packer_init(packer_t *p, int w, int h) {
  p->w = w > 0 ? w : 1;
  p->h = h > 0 ? h : 1;
  p->count = 0;
  p->x = 0;
  p->y = 0;
  p->row_h = 0;
}

/**
 * @brief Whether a rectangle fits at a position
 *
 * @param p packer
 * @param x left
 * @param y top
 * @param r rectangle size
 * @return true when no edge passes the atlas edge
 */
static bool fits(const packer_t *p, int x, int y, pack_rect_t r) {
  return r.w <= p->w - x && r.h <= p->h - y;
}

/**
 * @brief Place a rectangle and move the cursor behind it
 *
 * @param p packer
 * @param r rectangle with its position set
 * @return none
 */
static void place_rect(packer_t *p, pack_rect_t r) {
  p->row_h = r.y == p->y && p->row_h > r.h ? p->row_h : r.h;
  p->x = r.x + r.w + PACK_PAD;
  p->y = r.y;
  p->rects[p->count++] = r;
}

/**
 * @brief Choose a position in this row or the next
 *
 * @param p packer, not changed
 * @param r rectangle, receives its position
 * @return true when a position was found
 */
static bool find_spot(const packer_t *p, pack_rect_t *r) {
  r->x = p->x, r->y = p->y;
  if (fits(p, r->x, r->y, *r))
    return true;
  r->x = 0, r->y = p->y + p->row_h + PACK_PAD;
  return fits(p, r->x, r->y, *r);
}

bool packer_add(packer_t *p, int w, int h) {
  pack_rect_t r = {0, 0, w, h};
  if (w <= 0 || h <= 0 || p->count >= PACK_MAX || !find_spot(p, &r))
    return false;
  place_rect(p, r);
  return true;
}

int packer_count(const packer_t *p) { return p->count; }

pack_rect_t packer_rect(const packer_t *p, int i) {
  if (i < 0 || i >= p->count)
    return (pack_rect_t){0};
  return p->rects[i];
}
