/**
 * @file level.c
 * @brief The milestone level queries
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
#include "collide3d.h"
#include "light.h"
#include "raymath.h"
#include <math.h>

// Grid size.
#define W 10
#define H 8
// Farther than anything in the level.
#define FAR 1000.0f
// Gap between the feet and the body box, so the floor does not block.
#define SKIN 0.01f
// Lamp brightness and its loss per unit of distance.
#define LAMP 255
#define FALLOFF 45.0f

// Cell sector ids, row-major.
static const int CELLS[W * H] = {
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 0,
    0, 1, 2, 4, 1, 1, 3, 3, 1, 0, 0, 1, 2, 4, 1, 1, 3, 3, 1, 0,
    0, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 0,
    0, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
};
// Sector definitions, index 0 unused.
static const sector_t DEFS[] = {{0, 0}, {0, 3}, {1, 3}, {0, 1.4f}, {1.6f, 3}};
// The map.
static const sectormap_t MAP = {W, H, CELLS, DEFS, 5};
// Lamp positions.
static const Vector3 LAMPS[] = {{2.5f, 2.5f, 5.5f}, {8.0f, 2.5f, 1.5f}};
// Number of lamps.
#define LAMP_COUNT (int)(sizeof(LAMPS) / sizeof(LAMPS[0]))

// Solid parts of the level: at most a floor and a ceiling per cell.
static box_t blocks[W * H * 2];
// Boxes in use.
static int count;

/**
 * @brief Add the solid part of a cell between two heights
 *
 * @param x column
 * @param y row
 * @param low lower height
 * @param high upper height
 * @return none
 */
static void add_block(int x, int y, float low, float high) {
  blocks[count++] = (box_t){{(float)x, low, (float)y},
                            {(float)(x + 1), high, (float)(y + 1)}};
}

/**
 * @brief Add the ground and the ceiling of one cell, or a full block
 *
 * @param x column
 * @param y row
 * @return none
 */
static void add_cell(int x, int y) {
  int id = sector_id(&MAP, x, y);
  sector_t s = sector_get(&MAP, id);
  add_block(x, y, -FAR, id == 0 ? FAR : s.floor);
  if (id != 0)
    add_block(x, y, s.ceil, FAR);
}

void level_init(void) {
  count = 0;
  for (int i = 0; i < W * H; ++i)
    add_cell(i % W, i / W);
}

const sectormap_t *level_map(void) { return &MAP; }

int level_sector(Vector2 p) { return sector_at(&MAP, p); }

player_t level_spawn(void) {
  Vector2 p = {1.5f, 1.5f};
  return (player_t){p, sector_get(&MAP, level_sector(p)).floor};
}

/**
 * @brief Box as wide as the player between two heights
 *
 * @param p map position
 * @param low lower height
 * @param high upper height
 * @return box
 */
static box_t column(Vector2 p, float low, float high) {
  Vector3 center = {p.x, (low + high) / 2.0f, p.y};
  return box_make(center,
                  (Vector3){LEVEL_RADIUS, (high - low) / 2.0f, LEVEL_RADIUS});
}

/**
 * @brief Highest floor under the player that a step can reach
 *
 * @param p map position
 * @param feet current height of the feet
 * @return floor height, -FAR when there is none
 */
static float ground(Vector2 p, float feet) {
  box_t all = column(p, -FAR, FAR);
  float best = -FAR;
  for (int i = 0; i < count; ++i)
    if (blocks[i].max.y <= feet + LEVEL_STEP && box_overlap(all, blocks[i]))
      best = fmaxf(best, blocks[i].max.y);
  return best;
}

/**
 * @brief Whether the body fits at a place
 *
 * @param p map position
 * @param feet height of the feet
 * @return true when no solid part is touched
 */
static bool fits(Vector2 p, float feet) {
  box_t body = column(p, feet + SKIN, feet + LEVEL_HEAD);
  for (int i = 0; i < count; ++i)
    if (box_overlap(body, blocks[i]))
      return false;
  return true;
}

/**
 * @brief Take one step if the body fits at its end
 *
 * @param p player, updated
 * @param move step
 * @return none
 */
static void try_step(player_t *p, Vector2 move) {
  Vector2 to = Vector2Add(p->pos, move);
  float feet = ground(to, p->feet);
  if (fits(to, feet))
    *p = (player_t){to, feet};
}

void level_walk(player_t *p, Vector2 move) {
  try_step(p, (Vector2){move.x, 0.0f});
  try_step(p, (Vector2){0.0f, move.y});
}

/**
 * @brief Lowest ceiling above the player
 *
 * @param p player
 * @return ceiling height
 */
static float ceiling(const player_t *p) {
  box_t above = column(p->pos, p->feet + SKIN, FAR);
  float top = FAR;
  for (int i = 0; i < count; ++i)
    if (box_overlap(above, blocks[i]))
      top = fminf(top, blocks[i].min.y);
  return top;
}

Vector3 level_eye(const player_t *p) {
  float y = fminf(p->feet + LEVEL_EYE, ceiling(p) - LEVEL_GAP);
  return (Vector3){p->pos.x, y, p->pos.y};
}

/**
 * @brief The larger of two light levels
 *
 * @param a first level
 * @param b second level
 * @return larger level
 */
static int brighter(int a, int b) { return a > b ? a : b; }

unsigned char level_light(Vector3 p) {
  int best = LEVEL_DIM;
  for (int i = 0; i < LAMP_COUNT; ++i)
    best = brighter(best, light_at(p, LAMPS[i], LAMP, FALLOFF));
  return (unsigned char)best;
}

float level_wall(ray_t r) {
  float best = FAR, t;
  for (int i = 0; i < count; ++i)
    if (ray_box(r.origin, r.dir, blocks[i], &t))
      best = fminf(best, t);
  return best;
}

int level_target(ray_t r, const Vector3 *centers, const float *radii, int n) {
  float t;
  int i = pick_nearest(r, centers, radii, n, &t);
  return i >= 0 && t < level_wall(r) ? i : -1;
}
