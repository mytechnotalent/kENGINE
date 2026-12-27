/**
 * @file level.c
 * @brief The milestone level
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

#include "level.h"
#include "raymath.h"
#include <math.h>
#include <string.h>

// The level. The door cell starts as a wall.
static const char *const MAP[ROWS] = {
    "####################", "#......#...........#", "#......#...........#",
    "#......#....##.....#", "#......#....##.....#", "#......#....##.....#",
    "#......#...........#", "#......#....##.....#", "#......#...........#",
    "####################"};

void level_init(level_t *l) {
  for (int y = 0; y < ROWS; ++y)
    memcpy(l->cells[y], MAP[y], COLS + 1);
  l->door = (door_t){KEY_RED, false};
}

cell_t level_cell(Vector2 p) {
  return (cell_t){(int)floorf(p.x / CELL), (int)floorf(p.y / CELL)};
}

Vector2 level_center(cell_t c) {
  return (Vector2){((float)c.x + 0.5f) * CELL, ((float)c.y + 0.5f) * CELL};
}

/**
 * @brief Whether a point is in a solid cell or outside the level
 *
 * @param l level
 * @param x position
 * @param y position
 * @return true when solid
 */
static bool solid(const level_t *l, float x, float y) {
  cell_t c = level_cell((Vector2){x, y});
  if (c.x < 0 || c.y < 0 || c.x >= COLS || c.y >= ROWS)
    return true;
  return l->cells[c.y][c.x] == '#';
}

bool level_blocked(const level_t *l, Vector2 p, float r) {
  return solid(l, p.x - r, p.y - r) || solid(l, p.x + r, p.y - r) ||
         solid(l, p.x - r, p.y + r) || solid(l, p.x + r, p.y + r);
}

bool level_bump(level_t *l, Vector2 p, const keys_t *k) {
  cell_t c = level_cell(p), d = DOOR_CELL;
  if (c.x != d.x || c.y != d.y || !door_try(&l->door, k))
    return false;
  l->cells[d.y][d.x] = '.';
  return true;
}

/**
 * @brief The box of one cell
 *
 * @param x column
 * @param y row
 * @return box with the wall id
 */
static hs_box_t cell_box(int x, int y) {
  float left = (float)x * CELL, top = (float)y * CELL;
  return (hs_box_t){{left, top, -1}, {left + CELL, top + CELL, 1}, WALL_ID};
}

int level_boxes(const level_t *l, hs_box_t *out) {
  int n = 0;
  for (int i = 0; i < LEVEL_BOXES; ++i)
    if (l->cells[i / COLS][i % COLS] == '#')
      out[n++] = cell_box(i % COLS, i / COLS);
  return n;
}

bool level_sees(const level_t *l, Vector2 a, Vector2 b) {
  hs_box_t boxes[LEVEL_BOXES];
  int n = level_boxes(l, boxes);
  Vector3 from = {a.x, a.y, 0}, d = {b.x - a.x, b.y - a.y, 0};
  return !hs_cast(boxes, n, from, d, 1.0f).hit;
}

void level_field(const level_t *l, field_t *f, Vector2 target) {
  const char *rows[ROWS];
  for (int y = 0; y < ROWS; ++y)
    rows[y] = l->cells[y];
  grid_t g = {COLS, ROWS, rows};
  path_field(f, &g, level_cell(target));
}
