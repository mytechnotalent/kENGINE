/**
 * @file validate.c
 * @brief The map validator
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

#include "validate.h"
#include <math.h>

// Maximum step used by the reach test.
#define STEP 1.1f

// Names by kind.
static const char *NAMES[] = {
    "not loaded",  "size",          "undefined",   "heights", "spawn missing",
    "spawn solid", "thing outside", "unreachable", "tag",     "dropped"};
// Neighbor directions.
static const int DIRS[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};

/**
 * @brief Record one issue when there is room
 *
 * @param r report
 * @param kind issue kind
 * @param x column, -1 global
 * @param y row, -1 global
 * @return none
 */
static void add_issue(report_t *r, issue_kind_t kind, int x, int y) {
  if (r->count < ISSUE_MAX)
    r->list[r->count++] = (issue_t){kind, x, y};
}

/**
 * @brief Whether the loader finished reading the layers
 *
 * @param m map
 * @param r report
 * @return true when there are cells to check
 */
static bool check_load(const tiled_map_t *m, report_t *r) {
  if (m->error == TILED_OK || m->error > TILED_LAYER)
    return true;
  add_issue(r, ISSUE_LOAD, -1, -1);
  return false;
}

/**
 * @brief Check the dimensions
 *
 * @param m map
 * @param r report
 * @return true when the cells can be read
 */
static bool check_header(const tiled_map_t *m, report_t *r) {
  if (m->width > 0 && m->height > 0 && m->width <= MAP_MAX / m->height)
    return true;
  add_issue(r, ISSUE_SIZE, -1, -1);
  return false;
}

/**
 * @brief Check the definition behind one cell
 *
 * @param m map
 * @param r report
 * @param id sector id
 * @param x column
 * @param y row
 * @return none
 */
static void check_def(const tiled_map_t *m, report_t *r, int id, int x, int y) {
  if (!tiled_defined(m, id))
    add_issue(r, ISSUE_UNDEFINED, x, y);
  else if (m->defs[id].floor >= m->defs[id].ceil)
    add_issue(r, ISSUE_HEIGHTS, x, y);
}

/**
 * @brief Check one cell's sector
 *
 * @param m map
 * @param r report
 * @param x column
 * @param y row
 * @return none
 */
static void check_cell(const tiled_map_t *m, report_t *r, int x, int y) {
  int id = m->cells[y * m->width + x];
  if (id == 0)
    return;
  check_def(m, r, id, x, y);
}

/**
 * @brief Check every cell
 *
 * @param m map
 * @param r report
 * @return none
 */
static void check_cells(const tiled_map_t *m, report_t *r) {
  for (int y = 0; y < m->height; ++y)
    for (int x = 0; x < m->width; ++x)
      check_cell(m, r, x, y);
}

/**
 * @brief Check that things lie inside the grid
 *
 * @param m map
 * @param r report
 * @return none
 */
static void check_things(const tiled_map_t *m, report_t *r) {
  for (int i = 0; i < m->thing_count; ++i) {
    const thing_t *t = &m->things[i];
    if (t->x < 0 || t->y < 0 || t->x >= m->width || t->y >= m->height)
      add_issue(r, ISSUE_THING_OUTSIDE, t->x, t->y);
  }
}

/**
 * @brief Whether a cell is inside the grid and not solid
 *
 * @param m map
 * @param x column
 * @param y row
 * @return true when open
 */
static bool open_cell(const tiled_map_t *m, int x, int y) {
  if (x < 0 || y < 0 || x >= m->width || y >= m->height)
    return false;
  return tiled_defined(m, m->cells[y * m->width + x]);
}

/**
 * @brief Whether the spawn exists and is in an open cell
 *
 * @param m map
 * @return true when the player can stand there
 */
static bool spawn_ok(const tiled_map_t *m) {
  return m->has_spawn && open_cell(m, (int)m->spawn.x, (int)m->spawn.y);
}

/**
 * @brief Check the spawn
 *
 * @param m map
 * @param r report
 * @return none
 */
static void check_spawn(const tiled_map_t *m, report_t *r) {
  if (!m->has_spawn)
    add_issue(r, ISSUE_SPAWN_MISSING, -1, -1);
  else if (!spawn_ok(m))
    add_issue(r, ISSUE_SPAWN_SOLID, (int)m->spawn.x, (int)m->spawn.y);
}

/**
 * @brief Floor height of an open cell
 *
 * @param m map
 * @param x column
 * @param y row
 * @return height
 */
static float floor_of(const tiled_map_t *m, int x, int y) {
  return m->defs[m->cells[y * m->width + x]].floor;
}

/**
 * @brief Whether a step between two cells is allowed
 *
 * @param m map
 * @param x from column
 * @param y from row
 * @param nx to column
 * @param ny to row
 * @return true when walkable
 */
static bool step_ok(const tiled_map_t *m, int x, int y, int nx, int ny) {
  return open_cell(m, nx, ny) &&
         floor_of(m, nx, ny) - floor_of(m, x, y) <= STEP;
}

/**
 * @brief Queue one neighbor from a cell in direction d
 *
 * @param m map
 * @param x column
 * @param y row
 * @param d direction index
 * @param seen visited flags
 * @param queue queue
 * @param tail queue end
 * @return none
 */
static void visit(const tiled_map_t *m, int x, int y, int d, bool *seen,
                  int *queue, int *tail) {
  int nx = x + DIRS[d][0], ny = y + DIRS[d][1];
  if (!step_ok(m, x, y, nx, ny) || seen[ny * m->width + nx])
    return;
  seen[ny * m->width + nx] = true, queue[(*tail)++] = ny * m->width + nx;
}

/**
 * @brief Queue every walkable neighbor of a cell
 *
 * @param m map
 * @param cell cell index
 * @param seen visited flags
 * @param queue queue
 * @param tail queue end
 * @return new queue end
 */
static int push_neighbors(const tiled_map_t *m, int cell, bool *seen,
                          int *queue, int tail) {
  int x = cell % m->width, y = cell / m->width;
  for (int d = 0; d < 4; ++d)
    visit(m, x, y, d, seen, queue, &tail);
  return tail;
}

/**
 * @brief Flood the walkable cells from a start
 *
 * @param m map
 * @param start start cell index
 * @param seen visited flags, updated
 * @return none
 */
static void flood(const tiled_map_t *m, int start, bool *seen) {
  int queue[MAP_MAX], head = 0, tail = 0;
  seen[start] = true, queue[tail++] = start;
  while (head < tail)
    tail = push_neighbors(m, queue[head++], seen, queue, tail);
}

/**
 * @brief Report the first open cell that was not reached
 *
 * @param m map
 * @param r report
 * @param seen reached cells
 * @return none
 */
static void report_unreached(const tiled_map_t *m, report_t *r,
                             const bool *seen) {
  for (int i = 0; i < m->width * m->height; ++i)
    if (open_cell(m, i % m->width, i / m->width) && !seen[i]) {
      add_issue(r, ISSUE_UNREACHABLE, i % m->width, i / m->width);
      return;
    }
}

/**
 * @brief Report the first open cell the spawn cannot reach
 *
 * @param m map
 * @param r report
 * @return none
 */
static void check_reach(const tiled_map_t *m, report_t *r) {
  bool seen[MAP_MAX] = {0};
  flood(m, (int)m->spawn.y * m->width + (int)m->spawn.x, seen);
  report_unreached(m, r, seen);
}

/**
 * @brief Whether any sector has a tag
 *
 * @param m map
 * @param tag tag to look for
 * @return true when found
 */
static bool tag_exists(const tiled_map_t *m, int tag) {
  for (int id = 1; id < m->def_count; ++id)
    if (m->defined[id] && m->defs[id].tag == tag)
      return true;
  return false;
}

/**
 * @brief Check that every linedef tag names a sector
 *
 * @param m map
 * @param r report
 * @return none
 */
static void check_tags(const tiled_map_t *m, report_t *r) {
  for (int i = 0; i < m->line_count; ++i) {
    const linedef_t *l = &m->lines[i];
    if (l->tag != 0 && !tag_exists(m, l->tag))
      add_issue(r, ISSUE_TAG, (int)floorf(l->a.x), (int)floorf(l->a.y));
  }
}

/**
 * @brief Check the object layers
 *
 * @param m map
 * @param r report
 * @return none
 */
static void check_objects(const tiled_map_t *m, report_t *r) {
  check_things(m, r);
  check_tags(m, r);
  if (m->dropped > 0)
    add_issue(r, ISSUE_DROPPED, -1, -1);
}

/**
 * @brief Run every rule that reads cells or objects
 *
 * @param m map
 * @param r report
 * @return none
 */
static void check_content(const tiled_map_t *m, report_t *r) {
  check_cells(m, r);
  check_objects(m, r);
  check_spawn(m, r);
  if (spawn_ok(m))
    check_reach(m, r);
}

void validate_map(const tiled_map_t *m, report_t *r) {
  r->count = 0;
  if (check_load(m, r) && check_header(m, r))
    check_content(m, r);
}

bool report_ok(const report_t *r) { return r->count == 0; }

const char *issue_name(issue_kind_t k) {
  if (k < 0 || k >= ISSUE_KINDS)
    return "?";
  return NAMES[k];
}
