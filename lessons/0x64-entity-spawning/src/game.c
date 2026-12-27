/**
 * @file game.c
 * @brief Drawing the entities spawned from a map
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
#include "entities.h"
#include "tiledmap.h"
#include "textfile.h"
#include "raylib.h"

// Map file, relative to the lesson folder.
#define MAP_PATH "assets/sample.json"
// Maximum file size.
#define TEXT_MAX 262144
// Cell size on screen.
#define CELL 40

// Map, text and world.
static tiled_map_t map;
static char text[TEXT_MAX];
static world_t world;

/**
 * @brief Read the map file and log why it cannot be used
 *
 * @param none
 * @return true when the map is loaded
 */
static bool load_map(void) {
  if (file_read(MAP_PATH, text, sizeof(text)) < 0)
    text[0] = '\0';
  if (tiled_load(&map, text))
    return true;
  TraceLog(LOG_ERROR, "%s: %s", MAP_PATH, tiled_error_name(map.error));
  return false;
}

/**
 * @brief Load the map and spawn its things
 *
 * @param none
 * @return none
 */
static void load(void) {
  world_init(&world);
  if (load_map())
    spawn_things(&world, &map);
}

/**
 * @brief Draw the cells of a loaded map
 *
 * @param none
 * @return none
 */
static void draw_map(void) {
  for (int y = 0; y < map.height; ++y)
    for (int x = 0; x < map.width; ++x)
      DrawRectangle(x * CELL, y * CELL, CELL, CELL,
                    map.cells[y * map.width + x] ? SKYBLUE : DARKGRAY);
}

/**
 * @brief Draw the live entities, enemies red and the rest gold
 *
 * @param none
 * @return none
 */
static void draw_entities(void) {
  for (int i = 0; i < world.next; ++i)
    if (world.alive[i])
      DrawCircle((int)(world.slots[i].pos.x * (float)CELL),
                 (int)(world.slots[i].pos.y * (float)CELL), 8.0f,
                 world.slots[i].hp > 0 ? MAROON : GOLD);
}

/**
 * @brief Draw the entity counters
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("entities %d   next %d", world.live_count, world.next),
           10, 10, 16, DARKGRAY);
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
    draw();
  }
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x64: Spawning");
  load();
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
