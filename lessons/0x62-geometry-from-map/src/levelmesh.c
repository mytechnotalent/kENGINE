/**
 * @file levelmesh.c
 * @brief Turning a loaded map into a mesh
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
#include "sectors.h"
#include "quad.h"

// Neighbor directions.
static const int DIRS[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
// Sector view of the loaded map.
static sector_t converted[DEF_MAX];

/**
 * @brief Adapt the loaded map to the sector query type
 *
 * @param map loaded map
 * @return sector map view
 */
static sectormap_t to_sectors(const tiled_map_t *map) {
  for (int i = 0; i < map->def_count; ++i)
    converted[i] = (sector_t){map->defs[i].floor, map->defs[i].ceil};
  return (sectormap_t){map->width, map->height, map->cells, converted,
                       map->def_count};
}

/**
 * @brief Add one corner of a flat cell
 *
 * @param m mesh
 * @param x corner x
 * @param y corner y
 * @param h height
 * @param uv texture coordinate
 * @param c color
 * @return vertex index
 */
static int flat_vertex(mesh_t *m, int x, int y, float h, Vector2 uv, Color c) {
  return mesh_add_vertex(m, (Vector3){(float)x, h, (float)y}, uv, c);
}

/**
 * @brief Append one horizontal quad
 *
 * @param m mesh
 * @param x cell column
 * @param y cell row
 * @param h height
 * @param c color
 * @return none
 */
static void add_flat(mesh_t *m, int x, int y, float h, Color c) {
  int a = flat_vertex(m, x, y, h, (Vector2){0}, c);
  int b = flat_vertex(m, x + 1, y, h, (Vector2){1, 0}, c);
  int d = flat_vertex(m, x + 1, y + 1, h, (Vector2){1, 1}, c);
  int e = flat_vertex(m, x, y + 1, h, (Vector2){0, 1}, c);
  mesh_add_triangle(m, a, b, d), mesh_add_triangle(m, a, d, e);
}

/**
 * @brief Append a vertical quad
 *
 * @param m mesh
 * @param q corners
 * @param c color
 * @return none
 */
static void add_quad(mesh_t *m, const quad_t *q, Color c) {
  int a = mesh_add_vertex(m, q->corners[0], q->uvs[0], c);
  int b = mesh_add_vertex(m, q->corners[1], q->uvs[1], c);
  int d = mesh_add_vertex(m, q->corners[2], q->uvs[2], c);
  int e = mesh_add_vertex(m, q->corners[3], q->uvs[3], c);
  mesh_add_triangle(m, a, b, d), mesh_add_triangle(m, a, d, e);
}

/**
 * @brief Append a wall span between two floor points
 *
 * @param m mesh
 * @param a first floor point
 * @param b second floor point
 * @param sp span
 * @return none
 */
static void add_span(mesh_t *m, Vector2 a, Vector2 b, span_t sp) {
  if (sp.kind == SPAN_NONE)
    return;
  quad_t q = quad_wall(a, b, sp.top - sp.bottom, LEVEL_TEX_SCALE);
  for (int k = 0; k < 4; ++k)
    q.corners[k].y += sp.bottom;
  add_quad(m, &q, sp.kind == SPAN_CEIL ? DARKGRAY : GRAY);
}

/**
 * @brief Vertical edge segment
 *
 * @param x column
 * @param y row
 * @param dx step x
 * @param a first point
 * @param b second point
 * @return none
 */
static void edge_vertical(int x, int y, int dx, Vector2 *a, Vector2 *b) {
  float ex = (float)(x + (dx > 0));
  *a = (Vector2){ex, (float)y};
  *b = (Vector2){ex, (float)(y + 1)};
}

/**
 * @brief Horizontal edge segment
 *
 * @param x column
 * @param y row
 * @param dy step y
 * @param a first point
 * @param b second point
 * @return none
 */
static void edge_horizontal(int x, int y, int dy, Vector2 *a, Vector2 *b) {
  float ey = (float)(y + (dy > 0));
  *a = (Vector2){(float)x, ey};
  *b = (Vector2){(float)(x + 1), ey};
}

/**
 * @brief Edge between a cell and a neighbor
 *
 * @param x column
 * @param y row
 * @param dx step x
 * @param dy step y
 * @param a receives the first point
 * @param b receives the second point
 * @return none
 */
static void edge(int x, int y, int dx, int dy, Vector2 *a, Vector2 *b) {
  if (dx != 0)
    edge_vertical(x, y, dx, a, b);
  else
    edge_horizontal(x, y, dy, a, b);
}

/**
 * @brief Build the wall spans of one edge
 *
 * @param m mesh
 * @param sm sector view
 * @param x column
 * @param y row
 * @param d direction index
 * @return none
 */
static void build_edge(mesh_t *m, const sectormap_t *sm, int x, int y, int d) {
  Vector2 a, b;
  int dx = DIRS[d][0], dy = DIRS[d][1];
  edge(x, y, dx, dy, &a, &b);
  add_span(m, a, b, sector_lower(sm, x, y, dx, dy));
  add_span(m, a, b, sector_upper(sm, x, y, dx, dy));
}

/**
 * @brief Build one cell's flats and walls
 *
 * @param m mesh
 * @param sm sector view
 * @param x column
 * @param y row
 * @return none
 */
static void build_cell(mesh_t *m, const sectormap_t *sm, int x, int y) {
  sector_t s = sector_get(sm, sector_id(sm, x, y));
  add_flat(m, x, y, s.floor, LIGHTGRAY);
  add_flat(m, x, y, s.ceil, DARKGRAY);
  for (int d = 0; d < 4; ++d)
    build_edge(m, sm, x, y, d);
}

void build_level(mesh_t *m, const tiled_map_t *map) {
  sectormap_t sm = to_sectors(map);
  mesh_init(m);
  for (int y = 0; y < sm.height; ++y)
    for (int x = 0; x < sm.width; ++x)
      if (sector_id(&sm, x, y) != 0)
        build_cell(m, &sm, x, y);
}
