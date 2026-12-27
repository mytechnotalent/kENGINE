/**
 * @file game.c
 * @brief Window, loop and player movement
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
#include "counter.h"
#include "input.h"
#include "math2d.h"
#include "shape.h"
#include "raylib.h"

// Player square size in pixels.
#define PLAYER_SIZE 32.0f
// Player speed in pixels per second.
#define PLAYER_SPEED 360.0f

// Player center in screen pixels.
static Vector2 player;

/**
 * @brief Center the player and clear the counter
 *
 * @param none
 * @return none
 */
static void reset(void) {
  player = (Vector2){(float)SCREEN_W / 2.0f, (float)SCREEN_H / 2.0f};
  counter_reset();
}

/**
 * @brief Keep the player square inside the window
 *
 * @param none
 * @return none
 */
static void player_clamp(void) {
  Rectangle area = {0.0f, 0.0f, (float)SCREEN_W, (float)SCREEN_H};
  player = math2d_clamp(player, PLAYER_SIZE, area);
}

/**
 * @brief Move the player and count this frame
 *
 * @param none
 * @return none
 */
static void update(void) {
  float step = PLAYER_SPEED * GetFrameTime();
  player.x += input_x() * step, player.y += input_y() * step;
  player_clamp();
  counter_add(1);
  if (input_reset())
    reset();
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
  shape_square(player, PLAYER_SIZE, MAROON);
  shape_hud(counter_value(), SCREEN_H - 24);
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x04: Modules");
  SetTargetFPS(60);
  reset();
  loop();
  CloseWindow();
  return 0;
}
