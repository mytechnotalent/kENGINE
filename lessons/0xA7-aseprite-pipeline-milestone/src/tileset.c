/**
 * @file tileset.c
 * @brief Tileset slicing and GID flags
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

#include "tileset.h"

int tile_id(unsigned gid) { return (int)(gid & TILE_MASK); }

int tile_local(unsigned gid, int firstgid) {
  int id = tile_id(gid);
  return firstgid > 0 && id >= firstgid ? id - firstgid + 1 : 0;
}

/**
 * @brief One axis position of a tile
 *
 * @param margin image border
 * @param index tile column or row
 * @param size tile size on the axis
 * @param spacing gap between tiles
 * @return pixel position
 */
static float tile_axis(int margin, int index, int size, int spacing) {
  return (float)(margin + index * (size + spacing));
}

Rectangle tile_rect(const tileset_t *t, int id) {
  if (id <= 0 || t->columns <= 0)
    return (Rectangle){0};
  int i = id - 1;
  float x = tile_axis(t->margin, i % t->columns, t->tile_w, t->spacing);
  float y = tile_axis(t->margin, i / t->columns, t->tile_h, t->spacing);
  return (Rectangle){x, y, (float)t->tile_w, (float)t->tile_h};
}

Rectangle tile_rect_gid(const tileset_t *t, unsigned gid) {
  Rectangle r = tile_rect(t, tile_id(gid));
  if (tile_flip_h(gid))
    r.width = -r.width;
  if (tile_flip_v(gid))
    r.height = -r.height;
  return r;
}

bool tile_flip_h(unsigned gid) { return (gid & TILE_FLIP_H) != 0u; }

bool tile_flip_v(unsigned gid) { return (gid & TILE_FLIP_V) != 0u; }

bool tile_flip_d(unsigned gid) { return (gid & TILE_FLIP_D) != 0u; }
