/**
 * @file map.h
 * @brief Header for the Tiled map loader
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

#ifndef MAP_H
#define MAP_H

#include <stdbool.h>

// Maximum tiles in one map.
#define MAP_MAX 4096

/**
 * @brief A loaded tile grid
 */
typedef struct {
  int width;          // Width in tiles.
  int height;         // Height in tiles.
  int count;          // Tiles stored.
  int tiles[MAP_MAX]; // Sector ids, row-major.
} map_t;

/**
 * @brief Load a Tiled JSON map from text
 *
 * @param m receives the map, untouched on failure
 * @param text JSON text
 * @return true on success
 */
bool map_load_text(map_t *m, const char *text);

/**
 * @brief Load a Tiled JSON map from a file
 *
 * @param m receives the map, untouched on failure
 * @param path file path
 * @return true on success
 */
bool map_load_file(map_t *m, const char *path);

/**
 * @brief Tile at a grid position
 *
 * @param m map
 * @param x column
 * @param y row
 * @return sector id, 0 outside the map
 */
int map_tile(const map_t *m, int x, int y);

#endif // MAP_H
