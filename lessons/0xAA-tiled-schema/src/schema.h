/**
 * @file schema.h
 * @brief The rules a kENGINE Tiled map must follow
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

#ifndef SCHEMA_H
#define SCHEMA_H

#include <stdbool.h>

// Map schema version this book reads.
#define SCHEMA_VERSION 1
// Maximum layers.
#define SCHEMA_MAX_LAYERS 16
// Maximum name length, terminator included.
#define SCHEMA_NAME 32

/**
 * @brief One layer of a map
 */
typedef struct {
  char name[SCHEMA_NAME]; // Layer name.
  bool tiles;             // True for a tile layer, false for objects.
} schema_layer_t;

/**
 * @brief The parts of a map the schema looks at
 */
typedef struct {
  int version;        // schema_version property, 0 when missing.
  bool orthogonal;    // Square grid seen from above.
  bool infinite;      // Map without a fixed size.
  int tile_w, tile_h; // Tile size in pixels.
  int width, height;  // Map size in tiles.
  schema_layer_t layers[SCHEMA_MAX_LAYERS]; // Layers.
  int layer_count;                          // Layers used.
  int sector_count;                         // Objects in sector_defs.
  int bad_tag; // First linedef tag without a sector, 0 when none.
} schema_map_t;

/**
 * @brief Start an empty map description, which is not valid
 *
 * @param m map
 * @return none
 */
void schema_init(schema_map_t *m);

/**
 * @brief Record a layer
 *
 * @param m map
 * @param name layer name
 * @param tiles true for a tile layer
 * @return true when recorded
 */
bool schema_add_layer(schema_map_t *m, const char *name, bool tiles);

/**
 * @brief Whether a layer exists
 *
 * @param m map
 * @param name layer name
 * @return true when found
 */
bool schema_has_layer(const schema_map_t *m, const char *name);

/**
 * @brief Whether the map follows every rule
 *
 * @param m map
 * @return true when valid
 */
bool schema_valid(const schema_map_t *m);

/**
 * @brief The first broken rule
 *
 * @param m map
 * @return message, or "ok"
 */
const char *schema_error(const schema_map_t *m);

#endif // SCHEMA_H
