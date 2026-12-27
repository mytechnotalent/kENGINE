/**
 * @file tileset.h
 * @brief Header for tileset slicing and GID flags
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

#ifndef TILESET_H
#define TILESET_H

#include "raylib.h"
#include <stdbool.h>

// Tiled's GID flag bits.
#define TILE_FLIP_H 0x80000000u
#define TILE_FLIP_V 0x40000000u
#define TILE_FLIP_D 0x20000000u
// Mask for the tile id.
#define TILE_MASK 0x1FFFFFFFu

/**
 * @brief A sliced tileset image
 */
typedef struct {
  int columns; // Tiles per row.
  int tile_w;  // Tile width.
  int tile_h;  // Tile height.
  int margin;  // Border around the image.
  int spacing; // Gap between tiles.
} tileset_t;

/**
 * @brief Tile id of a GID
 *
 * @param gid global id with flags
 * @return id, 0 for empty
 */
int tile_id(unsigned gid);

/**
 * @brief Tile id inside one of a map's tilesets
 *
 * @param gid global id with flags
 * @param firstgid the tileset's firstgid from the map file
 * @return 1 for the tileset's first tile, 0 when the tile is not in it
 */
int tile_local(unsigned gid, int firstgid);

/**
 * @brief Source rectangle of a tile id
 *
 * @param t tileset
 * @param id tile id, 1-based
 * @return rectangle, zero for id 0
 */
Rectangle tile_rect(const tileset_t *t, int id);

/**
 * @brief Source rectangle for a GID with flips applied
 *
 * A horizontal flip is a negative width, a vertical flip a negative height.
 * The corner stays where it is: DrawTexturePro mirrors inside the rectangle.
 *
 * @param t tileset
 * @param gid global id with flags
 * @return source rectangle
 */
Rectangle tile_rect_gid(const tileset_t *t, unsigned gid);

/**
 * @brief Whether a GID is flipped horizontally
 *
 * @param gid global id
 * @return true when the bit is set
 */
bool tile_flip_h(unsigned gid);

/**
 * @brief Whether a GID is flipped vertically
 *
 * @param gid global id
 * @return true when the bit is set
 */
bool tile_flip_v(unsigned gid);

/**
 * @brief Whether a GID swaps its columns and rows
 *
 * @param gid global id
 * @return true when the bit is set
 */
bool tile_flip_d(unsigned gid);

#endif // TILESET_H
