/**
 * @file game.c
 * @brief Player state, update and draw for the shapes and input lesson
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
#include "input.h"
#include "math2d.h"
#include "shape.h"
#include "raylib.h"

// Player square size in pixels.
#define PLAYER_SIZE 32.0f
// Player speed in pixels per frame.
#define PLAYER_SPEED 6.0f

/**
 * @brief Player state
 */
typedef struct {
  Vector2 pos; // Center in screen pixels.
} player_t;

// The player.
static player_t player;

/**
 * @brief Center the player on screen
 *
 * @param none
 * @return none
 */
static void player_reset(void) {
  player.pos = (Vector2){(float)SCREEN_W / 2.0f, (float)SCREEN_H / 2.0f};
}

/**
 * @brief Keep the player square inside the window
 *
 * @param none
 * @return none
 */
static void player_clamp(void) {
  Rectangle area = {0.0f, 0.0f, (float)SCREEN_W, (float)SCREEN_H};
  player.pos = math2d_clamp(player.pos, PLAYER_SIZE, area);
}

/**
 * @brief Move the player from this frame's input
 *
 * @param none
 * @return none
 */
static void update(void) {
  player.pos.x += input_x() * PLAYER_SPEED;
  player.pos.y += input_y() * PLAYER_SPEED;
  player_clamp();
  if (input_reset())
    player_reset();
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
  shape_scene();
  shape_player(player.pos, PLAYER_SIZE);
  shape_mouse(GetMousePosition(), IsMouseButtonDown(MOUSE_BUTTON_LEFT));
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x01: Shapes and Input");
  SetTargetFPS(60);
  player_reset();
  loop();
  CloseWindow();
  return 0;
}
