/**
 * @file game.c
 * @brief Spawning entities with gameplay properties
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

#include "game.h"
#include "ecs.h"
#include "props.h"
#include "tiledmap.h"
#include "textfile.h"
#include "raylib.h"

// Map file, relative to the lesson folder.
#define MAP_PATH "assets/sample.json"
// Maximum file size.
#define TEXT_MAX 262144
// Cell size on screen.
#define CELL 40

// Map, its text, the properties and the world.
static tiled_map_t map;
static char text[TEXT_MAX];
static props_list_t things;
static world_t world;

/**
 * @brief Read the map file twice over: the grid, then the properties
 *
 * @param none
 * @return none
 */
static void load(void) {
  world_init(&world);
  if (file_read(MAP_PATH, text, sizeof(text)) < 0)
    text[0] = '\0';
  if (!tiled_load(&map, text) || !props_load(&things, text))
    TraceLog(LOG_ERROR, "%s: %s", MAP_PATH, tiled_error_name(map.error));
}

/**
 * @brief Copy properties into a slot
 *
 * @param s slot
 * @param p object
 * @return none
 */
static void set_slot(slot_t *s, const props_t *p) {
  s->pos = (Vector2){(float)p->x + 0.5f, (float)p->y + 0.5f};
  s->vel = (Vector2){p->speed, 0.0f};
  s->hp = p->hp;
}

/**
 * @brief Spawn one object as an entity
 *
 * @param p object
 * @return true when spawned
 */
static bool spawn_one(const props_t *p) {
  entity_t e = world_spawn(&world);
  if (e.index < 0 || !world_add(&world, e, COMP_POS | COMP_VEL | COMP_HP))
    return false;
  set_slot(world_get(&world, e), p);
  return true;
}

/**
 * @brief Spawn every parsed object
 *
 * @param none
 * @return none
 */
static void spawn_all(void) {
  for (int i = 0; i < things.count; ++i)
    spawn_one(&things.items[i]);
}

/**
 * @brief Wrap entities leaving the right edge
 *
 * @param none
 * @return none
 */
static void wrap_entities(void) {
  for (int i = 0; i < world.next; ++i)
    if (world.alive[i] && world.slots[i].pos.x * (float)CELL > (float)SCREEN_W)
      world.slots[i].pos.x = 0.0f;
}

/**
 * @brief Move and wrap the entities
 *
 * @param none
 * @return none
 */
static void update(void) {
  system_move(&world, GetFrameTime());
  wrap_entities();
}

/**
 * @brief Draw one entity as a disc sized by health
 *
 * @param s slot
 * @return none
 */
static void draw_disc(const slot_t *s) {
  float r = 5.0f + (float)s->hp * 0.2f;
  Color c = s->hp > 10 ? MAROON : GOLD;
  DrawCircle((int)(s->pos.x * (float)CELL), (int)(s->pos.y * (float)CELL), r,
             c);
}

/**
 * @brief Draw the entities, radius and color from their health
 *
 * @param none
 * @return none
 */
static void draw_entities(void) {
  for (int i = 0; i < world.next; ++i)
    if (world.alive[i])
      draw_disc(&world.slots[i]);
}

/**
 * @brief Draw the counters
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(
      TextFormat("objects %d   entities %d", things.count, world.live_count),
      10, 10, 16, DARKGRAY);
}

/**
 * @brief Draw the cells the entities move over
 *
 * @param none
 * @return none
 */
static void draw_map(void) {
  for (int y = 0; y < map.height; ++y)
    for (int x = 0; x < map.width; ++x)
      DrawRectangle(x * CELL, y * CELL, CELL - 1, CELL - 1,
                    map.cells[y * map.width + x] ? LIGHTGRAY : DARKGRAY);
}

/**
 * @brief Draw one frame
 *
 * @param none
 * @return none
 */
static void draw(void) {
  BeginDrawing();
  ClearBackground(RAYWHITE);
  draw_map();
  draw_entities();
  draw_hud();
  EndDrawing();
}

/**
 * @brief Run the game loop until the window closes
 *
 * @param none
 * @return none
 */
static void loop(void) {
  while (!WindowShouldClose()) {
    update();
    draw();
  }
}

/**
 * @brief Open the window and spawn the entities
 *
 * @param none
 * @return none
 */
static void setup(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x65: Objects");
  load();
  spawn_all();
  SetTargetFPS(60);
}

int game_run(void) {
  setup();
  loop();
  CloseWindow();
  return 0;
}
