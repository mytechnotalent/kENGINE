/**
 * @file player.c
 * @brief The player controller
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

#include "player.h"
#include <math.h>

/**
 * @brief Floor height of a cell
 *
 * @param m map
 * @param x column
 * @param y row
 * @return height, 0 outside
 */
static float cell_floor(const heightmap_t *m, int x, int y) {
  if (x < 0 || y < 0 || x >= m->width || y >= m->height)
    return 0.0f;
  char c = m->rows[y][x];
  return c == '#' ? 0.0f : (float)(c - '0') * UNIT;
}

/**
 * @brief Whether a position is blocked at a feet height
 *
 * Solid cells block; floors more than a step above the feet block.
 *
 * @param m map
 * @param x position
 * @param y position
 * @param feet feet height
 * @return true when blocked
 */
static bool blocked(const heightmap_t *m, float x, float y, float feet) {
  int cx = (int)floorf(x), cy = (int)floorf(y);
  if (cx < 0 || cy < 0 || cx >= m->width || cy >= m->height)
    return true;
  if (m->rows[cy][cx] == '#')
    return true;
  return cell_floor(m, cx, cy) - feet > STEP_UP;
}

/**
 * @brief Try one axis of movement
 *
 * @param p player
 * @param m map
 * @param dx x change
 * @param dy y change
 * @return none
 */
static void try_move(player_t *p, const heightmap_t *m, float dx, float dy) {
  if (!blocked(m, p->pos.x + dx, p->pos.y + dy, p->z))
    p->pos.x += dx, p->pos.y += dy;
}

/**
 * @brief Apply horizontal intent
 *
 * @param p player
 * @param c intent
 * @param m map
 * @param dt seconds
 * @return none
 */
static void move_horizontal(player_t *p, const cmd_t *c, const heightmap_t *m,
                            float dt) {
  try_move(p, m, c->move.x * PLAYER_SPEED * dt, 0.0f);
  try_move(p, m, 0.0f, c->move.y * PLAYER_SPEED * dt);
}

/**
 * @brief Apply the jump impulse
 *
 * @param p player
 * @param c intent
 * @return none
 */
static void jump(player_t *p, const cmd_t *c) {
  if (c->jump && p->grounded)
    p->vz = JUMP_SPEED, p->grounded = false;
}

/**
 * @brief Resolve the feet against the cell floor
 *
 * @param p player
 * @param m map
 * @return none
 */
static void land(player_t *p, const heightmap_t *m) {
  float floor = cell_floor(m, (int)floorf(p->pos.x), (int)floorf(p->pos.y));
  p->grounded = p->z <= floor;
  if (p->grounded)
    p->z = floor, p->vz = 0.0f;
}

/**
 * @brief Apply jump, gravity and the floor
 *
 * @param p player
 * @param c intent
 * @param m map
 * @param dt seconds
 * @return none
 */
static void move_vertical(player_t *p, const cmd_t *c, const heightmap_t *m,
                          float dt) {
  jump(p, c);
  p->vz -= GRAVITY * dt;
  p->z += p->vz * dt;
  land(p, m);
}

void player_init(player_t *p, Vector2 pos) {
  p->pos = pos;
  p->z = 0.0f, p->vz = 0.0f, p->yaw = 0.0f;
  p->grounded = false;
}

void player_update(player_t *p, const cmd_t *c, const heightmap_t *m,
                   float dt) {
  p->yaw += c->look;
  move_horizontal(p, c, m, dt);
  move_vertical(p, c, m, dt);
}
