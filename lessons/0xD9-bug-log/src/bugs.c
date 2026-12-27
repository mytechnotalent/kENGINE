/**
 * @file bugs.c
 * @brief Bug log with a regression test for every entry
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

#include "bugs.h"
#include "bot.h"
#include "item.h"
#include "mover.h"
#include "raymath.h"
#include "replay.h"
#include "savegame.h"
#include <math.h>
#include <string.h>

// Recording of the door bug.
#define DOOR_REPLAY "replays/door.txt"
// Save file of the walking field test.
#define SAVE_FILE "build/bugs.sav"
// Steps between two saves, and how long the loaded game is compared.
#define SAVE_EVERY 97
#define COMPARE 60
// Longest time for a level, in steps.
#define PATIENCE 36000
// Seconds a player waits before we call it forever.
#define FOREVER 60

// Levels, bot, run and recording used by the tests.
static sim_t sim, twin;
static bot_t bot;
static flow_t flow;
static replay_t replay;

/**
 * @brief Load one level for a test
 *
 * @param level level from 0
 * @return true on success
 */
static bool begin(int level) {
  flow_new(&flow, 1), flow.level = level;
  memset(&bot, 0, sizeof(bot));
  return flow_enter(&flow, &sim);
}

/**
 * @brief One step of the bot
 *
 * @param none
 * @return command the bot chose
 */
static cmd_t bot_step(void) {
  cmd_t c = bot_think(&bot, &sim);
  sim_tick(&sim, &c);
  return c;
}

/**
 * @brief Play the recording of the door bug without its last run
 *
 * @param none
 * @return true when the player stands in the doorway for five seconds now
 */
static bool stand_in_door(void) {
  if (!replay_load(&replay, DOOR_REPLAY) || !replay_start(&replay, &sim))
    return false;
  --replay.count, replay_play(&replay, &sim);
  return true;
}

/**
 * @brief Door: the player walks out of the doorway after five seconds
 *
 * @param none
 * @return true when the last commands of the recording moved the player
 */
static bool door_fixed(void) {
  if (!stand_in_door())
    return false;
  Vector2 stand = sim.player.pos;
  for (int i = 0; i < replay.runs[replay.count].steps; ++i)
    sim_tick(&sim, &replay.runs[replay.count].command);
  return Vector2Distance(stand, sim.player.pos) > 1.0f;
}

/**
 * @brief Move the doors while only the center of the player counts
 *
 * @param seconds time to pass
 * @return none
 */
static void move_doors_old(int seconds) {
  for (int i = 0; i < seconds * 60; ++i) {
    bool busy[DEF_MAX] = {false};
    level_mark(&sim.level, sim.player.pos, 0.0f, busy);
    mover_tick(&sim.level, busy, SIM_DT);
  }
}

/**
 * @brief Door: the same place with the old rule
 *
 * @param none
 * @return false because the player no longer fits where they stand
 */
static bool door_before(void) {
  bool ok = stand_in_door();
  move_doors_old(5);
  return !ok || level_fits(&sim.level, sim.player.pos, sim.player.z,
                           PLAYER_RADIUS, PLAYER_HEIGHT);
}

/**
 * @brief Whether every thing stands at the same place in both games
 *
 * @param none
 * @return true when all agree
 */
static bool same_places(void) {
  for (int i = 0; i < ENT_MAX; ++i)
    if (!Vector2Equals(sim.ents[i].pos, twin.ents[i].pos))
      return false;
  return true;
}

/**
 * @brief Give both games the same commands for a moment
 *
 * @param none
 * @return true when they stay the same
 */
static bool stay_same(void) {
  for (int i = 0; i < COMPARE; ++i) {
    cmd_t c = bot_step();
    sim_tick(&twin, &c);
  }
  return same_places();
}

/**
 * @brief Save and load, and play both games
 *
 * @param old true forgets the walking field, like the old save did
 * @return true when both games stay the same
 */
static bool reload(bool old) {
  static sim_t fresh;
  bool ok = save_write(SAVE_FILE, &flow, &sim) &&
            save_read(SAVE_FILE, &flow, &twin) && flow_enter(&flow, &fresh);
  if (old)
    twin.nav = fresh.nav;
  return ok && stay_same();
}

/**
 * @brief Play for a while, then save, load and compare
 *
 * @param old true forgets the walking field
 * @return true when the loaded game did not drift apart
 */
static bool save_later(bool old) {
  for (int i = 0; i < SAVE_EVERY; ++i)
    bot_step();
  return sim.status != SIM_PLAYING || reload(old);
}

/**
 * @brief Save many times during the first level
 *
 * @param old true forgets the walking field
 * @return true when no loaded game drifted apart
 */
static bool field_kept(bool old) {
  bool ok = begin(0);
  while (ok && sim.status == SIM_PLAYING && sim.tick < PATIENCE)
    ok = save_later(old);
  return ok;
}

/**
 * @brief Save: the loaded game goes on the same
 *
 * @param none
 * @return true when it does
 */
static bool field_fixed(void) { return field_kept(false); }

/**
 * @brief Save: the same without the walking field in the file
 *
 * @param none
 * @return false because the games drift apart
 */
static bool field_before(void) { return field_kept(true); }

/**
 * @brief Load the fifth level with a chaingun and all bullets in the bag
 *
 * @param none
 * @return true on success
 */
static bool begin_full(void) {
  bool ok = begin(4);
  sim.player.owned[WEAPON_CHAINGUN] = true;
  sim.player.ammo[AMMO_BULLETS] = AMMO_MAX[AMMO_BULLETS];
  return ok;
}

/**
 * @brief Bot: it leaves a level with a weapon that it already has
 *
 * @param none
 * @return true when it reaches the exit
 */
static bool bot_fixed(void) {
  bool ok = begin_full();
  while (ok && sim.status == SIM_PLAYING && sim.tick < PATIENCE)
    bot_step();
  return sim.status == SIM_DONE;
}

/**
 * @brief First thing of one kind in the level
 *
 * @param k kind that is in the level
 * @return thing
 */
static ent_t *find_kind(kind_t k) {
  ent_t *e = sim.ents;
  while (e->kind != k)
    ++e;
  return e;
}

/**
 * @brief Bot: the old rule was to stay until the weapon is gone
 *
 * @param none
 * @return false because a player with full bags never takes it
 */
static bool bot_before(void) {
  bool ok = begin_full();
  ent_t *gun = find_kind(K_CHAINGUN);
  sim.player.pos = gun->pos;
  for (int i = 0; i < FOREVER * 60; ++i)
    item_tick(&sim);
  return ok && gun->kind != K_CHAINGUN;
}

/**
 * @brief Play the first level for seven steps
 *
 * The search of the bot runs in every tenth step. Seven is none of them.
 *
 * @param none
 * @return true on success
 */
static bool begin_late(void) {
  bool ok = begin(0);
  for (int i = 0; i < 7; ++i)
    sim_tick(&sim, &(cmd_t){0});
  return ok;
}

/**
 * @brief Late start: a fresh bot searches first and then walks
 *
 * @param none
 * @return true when it finds a target in its first step
 */
static bool late_fixed(void) {
  bool ok = begin_late();
  bot_step();
  return ok && bot.ready && bot.target > 0;
}

/**
 * @brief Late start: follow the way back that no search has filled in
 *
 * The old bot did this without an end. This copy gives up.
 *
 * @param none
 * @return false because cell 0 leads to cell 0 forever
 */
static bool late_before(void) {
  bool ok = begin_late();
  int w = sim.level.map.width, c = bot.target, steps = 0;
  int here = (int)sim.player.pos.y * w + (int)sim.player.pos.x;
  while (c != here && bot.from[c] != here && steps < MAP_MAX)
    c = bot.from[c], ++steps;
  return !ok || steps < MAP_MAX;
}

/**
 * @brief Save a level with a fireball of this speed
 *
 * @param speed units per second
 * @return true when the loader accepts the file
 */
static bool load_fireball(float speed) {
  bool ok = begin(0);
  sim.ents[ENT_MAX - 1] = (ent_t){
      .kind = K_FIREBALL, .pos = sim.player.pos, .z = 1, .vel = {speed, 0, 0}};
  return ok && save_write(SAVE_FILE, &flow, &sim) &&
         save_read(SAVE_FILE, &flow, &twin);
}

/**
 * @brief Fireball: an absurd speed is refused, a normal one is loaded
 *
 * @param none
 * @return true when both are treated right
 */
static bool speed_fixed(void) {
  return load_fireball(7.0f) && !load_fireball(1e30f);
}

/**
 * @brief Fireball: the ray that the old game sent out for it
 *
 * @param none
 * @return false because its direction has length 0, so it never arrives
 */
static bool speed_before(void) {
  Vector3 way = Vector3Normalize((Vector3){1e30f, 0.0f, 0.0f});
  return Vector3Length(way) > 0.5f;
}

/**
 * @brief Whether the map lets a body walk into a cell
 *
 * @param x column
 * @param y row
 * @param z height of the feet
 * @return false for walls, high steps and low ceilings
 */
static bool may_enter(int x, int y, float z) {
  const sectormap_t map = level_view(&sim.level);
  int id = sector_id(&map, x, y);
  sector_t at = sim.level.live[id];
  return id != 0 && at.floor - z <= STEP_UP &&
         at.ceil - fmaxf(at.floor, z) >= PLAYER_HEIGHT;
}

/**
 * @brief Whether the game moves a body one cell along one axis
 *
 * @param from middle of a cell
 * @param step one cell along x or y
 * @param z height of the feet
 * @return true when it moved
 */
static bool moves(Vector2 from, Vector2 step, float z) {
  Vector2 to =
      level_slide(&sim.level, from, step, z, PLAYER_RADIUS, PLAYER_HEIGHT);
  return !Vector2Equals(from, to);
}

/**
 * @brief The answer of try_move in lessons 0x62 and 0x6F before the fix
 *
 * One function served both axes and took the changing coordinate first. For a
 * step along y it therefore asked about the cell with x and y swapped.
 *
 * @param from middle of a cell
 * @param step one cell along x or y
 * @param z height of the feet
 * @return true when the old code would have moved
 */
static bool moves_old(Vector2 from, Vector2 step, float z) {
  int x = (int)(from.x + step.x), y = (int)(from.y + step.y);
  return step.y != 0.0f ? may_enter(y, x, z) : may_enter(x, y, z);
}

/**
 * @brief Whether one step ends differently than the map says
 *
 * @param from middle of a cell
 * @param step one cell along x or y
 * @param old true asks the old code instead of the game
 * @return true for a wrong answer
 */
static bool wrong_step(Vector2 from, Vector2 step, bool old) {
  float z = level_floor(&sim.level, from, 0.0f);
  Vector2 to = Vector2Add(from, step);
  bool moved = old ? moves_old(from, step, z) : moves(from, step, z);
  return moved != may_enter((int)to.x, (int)to.y, z);
}

/**
 * @brief Count the wrong answers for the four steps out of one cell
 *
 * @param cell cell index
 * @param old true asks the old code
 * @return 0 to 4
 */
static int wrong_here(int cell, bool old) {
  static const Vector2 STEPS[4] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
  int w = sim.level.map.width, wrong = 0;
  Vector2 from = {(float)(cell % w) + 0.5f, (float)(cell / w) + 0.5f};
  for (int i = 0; i < 4; ++i)
    wrong += wrong_step(from, STEPS[i], old);
  return wrong;
}

/**
 * @brief Count the wrong answers in the level that is loaded
 *
 * @param old true asks the old code
 * @param all counts the steps tried
 * @return number of wrong answers
 */
static int wrong_in_level(bool old, int *all) {
  const tiled_map_t *m = &sim.level.map;
  int wrong = 0;
  for (int i = 0; i < m->width * m->height; ++i)
    if (m->cells[i] != 0)
      *all += 4, wrong += wrong_here(i, old);
  return wrong;
}

int bugs_wrong_steps(bool old, int *all) {
  int wrong = 0;
  *all = 0;
  for (int level = 0; level < CAMPAIGN_COUNT; ++level)
    if (begin(level))
      wrong += wrong_in_level(old, all);
  return wrong;
}

/**
 * @brief Axes: the game goes through every opening and through no wall
 *
 * @param none
 * @return true when every step in all levels is right
 */
static bool axes_fixed(void) {
  int all;
  return bugs_wrong_steps(false, &all) == 0 && all > 0;
}

/**
 * @brief Axes: the same with the old code
 *
 * @param none
 * @return false because many steps are wrong
 */
static bool axes_before(void) {
  int all;
  return bugs_wrong_steps(true, &all) == 0;
}

// The log.
static const bug_t LOG[] = {
    {"The door that closed on a shoulder", "sim.c",
     "A player stopped at the edge of a doorway. The door came down and the "
     "player could never move again.",
     "Only the sector under the center of the body kept the door open. The "
     "body is 0.6 units wide, so a shoulder could be under the door.",
     "level_mark marks the sectors under all four corners of the body.",
     door_fixed, door_before},
    {"The loaded game that drifted apart", "savegame.c",
     "After loading a save, enemies walked another way than in the game that "
     "was saved.",
     "The walking field was not in the file. Until its next update enemies "
     "used the field of a fresh level.",
     "The chunk WRLD stores the field, two bytes for each cell.", field_fixed,
     field_before},
    {"The bot that waited forever", "bot.c",
     "The test player stood on a chaingun and never left the level.",
     "It wanted every weapon it saw. A player who has the weapon and full "
     "ammunition does not take it, so it stayed on the floor.",
     "wanted() asks for a weapon only while the player does not own it.",
     bot_fixed, bot_before},
    {"The swapped x and y", "try_move, lessons 0x62 and 0x6F",
     "Walking up or down stopped in open space and could enter walls.",
     "One function moved x and y and passed the moving coordinate first. For "
     "y that asked the map about column y and row x.",
     "The step is a Vector2, so x stays x. This game uses level_slide.",
     axes_fixed, axes_before},
    {"The bot that thought in circles", "bot.c",
     "A test that started a fresh bot in the middle of a level never ended.",
     "The bot searches in every tenth step. A fresh bot at step 7 followed "
     "a way that no search had filled in: from cell 0 to cell 0.",
     "The field ready makes the first call search, whatever the step is.",
     late_fixed, late_before},
    {"The fireball that was too fast", "savegame.c",
     "A save edited by hand, with a new checksum, froze the game.",
     "A speed of 1e30 squared is too big for a float. The direction became "
     "0, and a ray that does not move never meets a wall.",
     "sane_ent refuses every speed above 100 units per second.", speed_fixed,
     speed_before}};

int bugs_count(void) { return (int)(sizeof(LOG) / sizeof(LOG[0])); }

const bug_t *bugs_get(int i) { return &LOG[i]; }
