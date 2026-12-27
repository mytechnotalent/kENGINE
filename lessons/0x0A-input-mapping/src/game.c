/**
 * @file game.c
 * @brief Moving a square through named actions, with rebinding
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
#include "action.h"
#include "input.h"
#include "shape.h"
#include "raylib.h"
#include "raymath.h"

// Player square size in pixels.
#define PLAYER_SIZE 32.0f
// Half the player size.
#define HALF (PLAYER_SIZE / 2.0f)
// Player speed in pixels per second.
#define SPEED 360.0f

// Player center in screen pixels.
static Vector2 player;
// Action being rebound.
static action_t selected;
// Waiting for the new key.
static bool waiting;

/**
 * @brief Center the player on screen
 *
 * @param none
 * @return none
 */
static void reset_player(void) {
  player = (Vector2){(float)SCREEN_W / 2.0f, (float)SCREEN_H / 2.0f};
}

/**
 * @brief Move the player from the bound actions
 *
 * @param none
 * @return none
 */
static void update_player(void) {
  float dx = (float)(input_down(ACTION_RIGHT) - input_down(ACTION_LEFT));
  float dy = (float)(input_down(ACTION_DOWN) - input_down(ACTION_UP));
  float step = SPEED * GetFrameTime();
  player.x = Clamp(player.x + dx * step, HALF, SCREEN_W - HALF);
  player.y = Clamp(player.y + dy * step, HALF, SCREEN_H - HALF);
}

/**
 * @brief Cycle the selected action and start a rebind
 *
 * @param none
 * @return none
 */
static void update_select(void) {
  if (IsKeyPressed(KEY_TAB))
    selected = (action_t)((selected + 1) % ACTION_COUNT);
  if (IsKeyPressed(KEY_ENTER))
    waiting = true;
}

/**
 * @brief Bind the next printable key to the selected action
 *
 * @param none
 * @return none
 */
static void update_bind(void) {
  int key = input_pressed_key();
  if (key != 0)
    action_bind(selected, key), waiting = false;
}

/**
 * @brief Advance one frame
 *
 * @param none
 * @return none
 */
static void update(void) {
  update_select();
  if (waiting)
    update_bind();
  else
    update_player();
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
  shape_player(player, PLAYER_SIZE, MAROON);
  shape_actions(selected, waiting);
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
 * @brief Set up the bindings, the player and the frame cap
 *
 * @param none
 * @return none
 */
static void game_init(void) {
  SetTargetFPS(60);
  action_reset();
  reset_player();
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x0A: Input");
  game_init();
  loop();
  CloseWindow();
  return 0;
}
