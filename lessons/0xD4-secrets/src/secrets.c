/**
 * @file secrets.c
 * @brief Measuring the secrets of the campaign
 * @author Kevin Thomas
 * @date December 26, 2026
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

#include "secrets.h"
#include "bot.h"
#include "raymath.h"
#include <math.h>
#include <string.h>

// Longest try for one level in steps: ten minutes.
#define LEVEL_STEPS 36000
// Distance at which a player can study a wall, in units.
#define STUDY 8.0f
// How far in front of the door the view test ends, in units.
#define IN_FRONT 0.6f

// Neighbor steps.
static const int DIRS[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
// The level in play and its player.
static sim_t sim;
static bot_t bot;
// Cells behind the hidden door, and the cell of the door, -1 for none.
static bool room[MAP_MAX];
static int door;

/**
 * @brief Center of a cell
 *
 * @param c cell index
 * @return point on the map
 */
static Vector2 center(int c) {
  int w = sim.level.map.width;
  return (Vector2){(float)(c % w) + 0.5f, (float)(c / w) + 0.5f};
}

/**
 * @brief Add a cell to the secret room, then its neighbors
 *
 * A sector with a tag is a door: it ends the room. Walls end it, too.
 *
 * @param c cell index
 * @return none
 */
static void fill(int c) {
  int id = sim.level.map.cells[c], w = sim.level.map.width;
  bool shut = sim.level.map.defs[id].tag != 0;
  door = shut ? c : door;
  if (id == 0 || room[c] || shut)
    return;
  room[c] = true, fill(c - 1), fill(c + 1), fill(c - w), fill(c + w);
}

/**
 * @brief Find the first secret line
 *
 * @param none
 * @return line index, -1 when the level has none
 */
static int find_line(void) {
  for (int i = 0; i < sim.level.map.line_count; ++i)
    if (sim.level.map.lines[i].special == SP_SECRET)
      return i;
  return -1;
}

/**
 * @brief Middle of a line
 *
 * @param line line index
 * @return point on the map
 */
static Vector2 middle(int line) {
  const linedef_t *l = &sim.level.map.lines[line];
  return Vector2Lerp(l->a, l->b, 0.5f);
}

/**
 * @brief Find the room and the door behind a secret line
 *
 * @param line line index, -1 leaves both empty
 * @return middle of the line
 */
static Vector2 explore(int line) {
  memset(room, 0, sizeof(room)), door = -1;
  if (line < 0)
    return (Vector2){0};
  Vector2 at = middle(line);
  fill((int)at.y * sim.level.map.width + (int)at.x);
  return at;
}

/**
 * @brief Whether a cell belongs to the walls around the level
 *
 * @param c cell index
 * @return true for solid rock
 */
static bool solid(int c) { return sim.level.map.cells[c] == 0; }

/**
 * @brief Note the pictures on the door and on the wall beside it
 *
 * @param s description
 * @return none
 */
static void compare(secret_t *s) {
  const tiled_map_t *m = &sim.level.map;
  s->door = center(door), s->door_tile = m->walls[door];
  for (int d = 0; d < 4; ++d) {
    int c = door + DIRS[d][0] + DIRS[d][1] * m->width;
    s->wall_tile = solid(c) ? m->walls[c] : s->wall_tile;
  }
}

/**
 * @brief Count the items that lie in the secret room
 *
 * @param s description
 * @return none
 */
static void list_items(secret_t *s) {
  int w = sim.level.map.width;
  for (int i = 0; i < MAP_MAX; ++i)
    s->cells += room[i];
  for (const ent_t *e = sim.ents; e < sim.ents + ENT_MAX; ++e)
    if (kind_is_item(e->kind) && room[(int)e->pos.y * w + (int)e->pos.x])
      ++s->gives[e->kind];
}

bool secret_survey(int level, secret_t *out) {
  *out = (secret_t){.line = -1};
  if (!sim_load(&sim, CAMPAIGN[level].file, 1))
    return false;
  out->line = find_line(), out->at = explore(out->line);
  return door >= 0 ? compare(out), list_items(out) : (void)0, true;
}

/**
 * @brief Whether the player could study the hidden door now
 *
 * @param none
 * @return true when it is near and nothing stands in between
 */
static bool door_in_view(void) {
  Vector2 to = Vector2MoveTowards(center(door), sim.player.pos, IN_FRONT);
  Vector3 front = {to.x, sim_eye(&sim).y, to.y};
  return Vector2Distance(sim.player.pos, to) < STUDY &&
         level_sees(&sim.level, sim_eye(&sim), front);
}

/**
 * @brief Watch how the player passes the unopened door
 *
 * @param r run
 * @return none
 */
static void watch(secret_run_t *r) {
  if (door < 0 || r->found_at >= 0.0f)
    return;
  float gap = Vector2Distance(center(door), sim.player.pos);
  r->closest = fminf(r->closest, gap),
  r->in_view += door_in_view() ? SIM_DT : 0.0f;
  r->found_at = sim.events & EV_SECRET ? (float)sim.tick * SIM_DT : -1.0f;
}

/**
 * @brief Play one step and watch it
 *
 * @param r run
 * @return none
 */
static void step(secret_run_t *r) {
  cmd_t c = bot_think(&bot, &sim);
  sim_tick(&sim, &c), watch(r);
}

/**
 * @brief Load a level and find its hidden door
 *
 * @param level level number from 0
 * @param skill difficulty
 * @param sealed true fills the door with rock
 * @return none
 */
static void prepare(int level, int skill, bool sealed) {
  sim_load(&sim, CAMPAIGN[level].file, skill);
  explore(find_line()), memset(&bot, 0, sizeof(bot));
  if (sealed && door >= 0)
    sim.level.map.cells[door] = 0;
}

secret_run_t secret_play(int level, int skill, bool sealed) {
  secret_run_t r = {.found_at = -1.0f, .closest = 1000.0f};
  prepare(level, skill, sealed);
  while (sim.status == SIM_PLAYING && sim.tick < LEVEL_STEPS)
    step(&r);
  r.health = sim.player.health.hp, r.armor = sim.player.health.armor;
  return r.done = sim.status == SIM_DONE, r;
}
