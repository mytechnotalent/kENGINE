/**
 * @file game.c
 * @brief Window, loop and the bridge to the entity array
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
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS
 * IN THE SOFTWARE.
 */

#include "game.h"
#include "entity.h"
#include "input.h"
#include "raylib.h"

// Play area inset from the window edge, in pixels.
#define MARGIN 20.0f

/**
 * @brief Rectangle entities bounce inside
 *
 * @param none
 * @return play area
 */
static Rectangle play_area(void) {
  float w = (float)SCREEN_W - 2.0f * MARGIN;
  float h = (float)SCREEN_H - 2.0f * MARGIN;
  return (Rectangle){MARGIN, MARGIN, w, h};
}

/**
 * @brief Spawn, reset and move entities
 *
 * @param none
 * @return none
 */
static void update(void) {
  float dt = GetFrameTime();
  if (input_reset())
    entity_reset();
  if (input_click())
    entity_spawn(GetMousePosition());
  entity_update(dt, play_area());
}

/**
 * @brief Draw the entity count and the FPS counter
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("entities: %d / %d", entity_count(), MAX_ENTITIES), 10,
           SCREEN_H - 24, 16, DARKGRAY);
  DrawFPS(10, 10);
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
  DrawRectangleLinesEx(play_area(), 1.0f, LIGHTGRAY);
  entity_draw();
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

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x03: Data");
  SetTargetFPS(60);
  entity_reset();
  loop();
  CloseWindow();
  return 0;
}
