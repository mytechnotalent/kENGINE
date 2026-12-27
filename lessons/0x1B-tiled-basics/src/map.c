/**
 * @file map.c
 * @brief The Tiled map loader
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

#include "map.h"
#include "json.h"
#include "textfile.h"
#include <math.h>
#include <stdint.h>
#include <string.h>

// Maximum JSON size in bytes, terminator included.
#define MAP_TEXT 262144
// Tiled's GID flag bits (flip and rotate).
#define GID_MASK 0x1FFFFFFFu

// Text of the file being read. doc keeps slices into it.
static char text_buf[MAP_TEXT];
// Document of the map being read.
static json_t doc;
// Map being built, copied to the caller once it is complete.
static map_t next;

/**
 * @brief Read one side of the map
 *
 * @param root root node
 * @param key member name
 * @return whole number from 1 to MAP_MAX, or 0 for anything else
 */
static int read_side(const json_node_t *root, const char *key) {
  double v = json_number(json_get(&doc, root, key), 0);
  return v >= 1 && v <= MAP_MAX && v == floor(v) ? (int)v : 0;
}

/**
 * @brief Read width and height from the root object
 *
 * @param m map
 * @param root root node
 * @return true when the size is usable
 */
static bool read_size(map_t *m, const json_node_t *root) {
  m->width = read_side(root, "width");
  m->height = read_side(root, "height");
  m->count = 0;
  return m->width > 0 && m->height > 0 && m->width <= MAP_MAX / m->height;
}

/**
 * @brief Tile id at an index, masked
 *
 * @param data array node
 * @param i index
 * @return tile id, 0 for a number that is not a GID
 */
static int tile_at(const json_node_t *data, int i) {
  double v = json_number(json_at(&doc, data, i), 0);
  if (!(v >= 0 && v <= UINT32_MAX))
    return 0;
  return (int)((uint32_t)v & GID_MASK);
}

/**
 * @brief Copy one layer's data into the grid
 *
 * @param m map
 * @param data array node
 * @return true when there is exactly one number per cell
 */
static bool copy_tiles(map_t *m, const json_node_t *data) {
  int n = json_child_count(&doc, data);
  if (n != m->width * m->height)
    return false;
  for (int i = 0; i < n; ++i)
    m->tiles[i] = tile_at(data, i);
  return m->count = n, true;
}

/**
 * @brief Whether a layer is named sectors
 *
 * @param layer layer object
 * @return true when it is the sectors layer
 */
static bool is_sectors(const json_node_t *layer) {
  char name[32];
  if (json_string(json_get(&doc, layer, "name"), name, sizeof(name)) == NULL)
    return false;
  return strcmp(name, "sectors") == 0;
}

/**
 * @brief Read one layer when it is the sectors layer
 *
 * @param m map
 * @param layer layer object
 * @return true when the sectors layer was copied
 */
static bool read_layer(map_t *m, const json_node_t *layer) {
  if (!is_sectors(layer))
    return false;
  const json_node_t *data = json_get(&doc, layer, "data");
  return data && copy_tiles(m, data);
}

/**
 * @brief Find and read the sectors layer
 *
 * @param m map
 * @param root root node
 * @return true when the layer was found
 */
static bool read_layers(map_t *m, const json_node_t *root) {
  const json_node_t *layers = json_get(&doc, root, "layers");
  for (int i = 0; layers && i < json_child_count(&doc, layers); ++i)
    if (read_layer(m, json_at(&doc, layers, i)))
      return true;
  return false;
}

bool map_load_text(map_t *m, const char *text) {
  const json_node_t *root = json_parse(&doc, text) ? json_root(&doc) : NULL;
  if (!read_size(&next, root) || !read_layers(&next, root))
    return false;
  *m = next;
  return true;
}

bool map_load_file(map_t *m, const char *path) {
  if (file_read(path, text_buf, sizeof(text_buf)) < 0)
    return false;
  return map_load_text(m, text_buf);
}

int map_tile(const map_t *m, int x, int y) {
  if (x < 0 || y < 0 || x >= m->width || y >= m->height)
    return 0;
  return m->tiles[y * m->width + x];
}
