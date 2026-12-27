/**
 * @file levelmesh_test.c
 * @brief Tests for building a mesh from a map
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
 * FROM, CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS
 * IN THE SOFTWARE.
 */

#include "levelmesh.h"
#include "tiledmap.h"
#include <assert.h>

// Property list and layers of a small test map.
#define DEF(id, floor, ceil)                                                   \
  "{\"properties\": [{\"name\": \"id\", \"value\": " id "},"                   \
  "{\"name\": \"floor\", \"value\": " floor "},"                               \
  "{\"name\": \"ceil\", \"value\": " ceil "}]}"
#define START "{\"type\": \"player_start\", \"x\": 0, \"y\": 0}"
#define GRID(name, data) "{\"name\": \"" name "\", \"data\": [" data "]},"
#define OBJECTS(name, list) "{\"name\": \"" name "\", \"objects\": [" list "]}"
#define MAP(w, cells, defs, things)                                            \
  "{\"width\": " w ", \"height\": 1, \"tilewidth\": 8,"                        \
  "\"properties\": [{\"name\": \"schema_version\", \"value\": 1}],"            \
  "\"layers\": [" GRID("sectors", cells) GRID("walls", cells)                  \
      GRID("floors", cells) GRID("ceilings", cells)                            \
          OBJECTS("sector_defs", defs) "," OBJECTS("things", things) "]}"

// One cell of floor 0 and ceiling 3.
static const char *ONE = MAP("1", "1", DEF("1", "0", "3"), START);
// Two cells of the same sector.
static const char *TWO = MAP("2", "1, 1", DEF("1", "0", "3"), START);
// Two cells with different floors.
static const char *STEP =
    MAP("2", "1, 2", DEF("1", "0", "3") "," DEF("2", "1", "3"), START);
// Two cells with different ceilings.
static const char *LINTEL =
    MAP("2", "1, 3", DEF("1", "0", "3") "," DEF("3", "0", "2"), START);

/**
 * @brief Load a map, build it and check the counts
 *
 * @param json map text
 * @param verts expected vertices
 * @param tris expected triangles
 * @return none
 */
static void expect(const char *json, int verts, int tris) {
  static tiled_map_t map;
  static mesh_t m;
  assert(tiled_load(&map, json));
  build_level(&m, &map);
  assert(m.vcount == verts && mesh_triangles(&m) == tris);
}

int main(void) {
  expect(ONE, 24, 12);
  expect(TWO, 40, 20);
  expect(STEP, 48, 24);
  expect(LINTEL, 48, 24);
  return 0;
}
