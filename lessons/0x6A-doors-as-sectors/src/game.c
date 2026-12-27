/**
 * @file game.c
 * @brief Walking under two doors of different heights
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
#include "doors.h"
#include "mover.h"
#include "raylib.h"
#include "raymath.h"
#include <math.h>

// Player height in world units.
#define PLAYER_H 1.8f
// Player half width and speed.
#define HALF 10.0f
#define SPEED 260.0f
// Pixels per world unit.
#define SCALE 60.0f
// Ground line.
#define GROUND ((float)SCREEN_H - 40.0f)
// Height of the wall the doors hang in.
#define WALL_TOP 4.0f
// Longest step the simulation takes, so the player can not jump past a door.
#define DT_MAX 0.05f
// Trigger distance.
#define NEAR 70.0f

// Door set.
static doors_t doors;
// Player x.
static float px = 100.0f;
// Door columns.
static const int COLS[] = {300, 600};
// Solid part of each door, and how often it was rebuilt.
static Rectangle slabs[2];
static int rebuilds;

/**
 * @brief Screen y of a world height
 *
 * @param h height
 * @return pixel row
 */
static float screen_y(float h) { return GROUND - h * SCALE; }

/**
 * @brief Whether a position is blocked by a closed door
 *
 * @param x position
 * @return true when blocked
 */
static bool blocked_at(float x) {
  for (int i = 0; i < 2; ++i)
    if (fabsf(x - (float)COLS[i]) < 18.0f)
      return !doors_passable(&doors, COLS[i], PLAYER_H);
  return false;
}

/**
 * @brief Move the player unless blocked
 *
 * @param dt seconds since the last frame
 * @return none
 */
static void update_player(float dt) {
  float d = (float)(IsKeyDown(KEY_D) - IsKeyDown(KEY_A));
  float nx = Clamp(px + d * SPEED * dt, HALF, (float)SCREEN_W - HALF);
  if (!blocked_at(nx))
    px = nx;
}

/**
 * @brief Rebuild the solid part of each door from its live ceiling
 *
 * @param none
 * @return none
 */
static void build_slabs(void) {
  for (int i = 0; i < 2; ++i) {
    float gap = doors_ceil(&doors, COLS[i], 0.0f);
    slabs[i] = (Rectangle){(float)COLS[i] - 10.0f, screen_y(WALL_TOP), 20.0f,
                           (WALL_TOP - gap) * SCALE};
  }
  ++rebuilds;
}

/**
 * @brief Trigger nearby doors, advance them and rebuild when one moved
 *
 * @param dt seconds since the last frame
 * @return none
 */
static void update_doors(float dt) {
  for (int i = 0; i < 2; ++i)
    if (fabsf(px - (float)COLS[i]) < NEAR)
      doors_trigger(&doors, COLS[i]);
  if (doors_update(&doors, dt))
    build_slabs();
}

/**
 * @brief Advance one frame
 *
 * @param none
 * @return none
 */
static void update(void) {
  float dt = fminf(GetFrameTime(), DT_MAX);
  update_player(dt);
  update_doors(dt);
}

/**
 * @brief Draw the solid part of a door, the gap below it is the opening
 *
 * @param i door index
 * @return none
 */
static void draw_door(int i) {
  DrawRectangleRec(slabs[i], MAROON);
  DrawRectangleLinesEx(slabs[i], 1.0f, DARKGRAY);
}

/**
 * @brief Draw the player square
 *
 * @param none
 * @return none
 */
static void draw_player(void) {
  DrawRectangle((int)(px - HALF), (int)screen_y(PLAYER_H), (int)(2 * HALF),
                (int)(PLAYER_H * SCALE), ORANGE);
}

/**
 * @brief Draw the ground, doors and player
 *
 * @param none
 * @return none
 */
static void draw_scene(void) {
  DrawLine(0, (int)GROUND, SCREEN_W, (int)GROUND, DARKGRAY);
  draw_door(0);
  draw_door(1);
  draw_player();
}

/**
 * @brief Draw the ceiling heights, the rebuild count and the keys
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("door 0 ceil %.2f  door 1 ceil %.2f  rebuilds %d",
                      doors_ceil(&doors, COLS[0], 0.0f),
                      doors_ceil(&doors, COLS[1], 0.0f), rebuilds),
           10, 10, 16, DARKGRAY);
  DrawText("A/D move  Esc quit", 10, 30, 16, GRAY);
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
  draw_scene();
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
 * @brief Create the two doors and start the loop
 *
 * @param none
 * @return none
 */
static void game_init(void) {
  doors_init(&doors);
  doors_add(&doors, COLS[0], 0.0f, 0.0f, 3.0f);
  doors_add(&doors, COLS[1], 0.0f, 0.0f, 1.2f);
  build_slabs();
  SetTargetFPS(60);
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x6A: Door Sectors");
  game_init();
  loop();
  CloseWindow();
  return 0;
}
