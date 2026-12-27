/**
 * @file game.c
 * @brief Saving and loading the player state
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
#include "save.h"
#include "raylib.h"
#include "raymath.h"

// Save file, relative to the lesson folder.
#define SAVE_PATH "kengine.sav"
// Player square size in pixels.
#define PLAYER_SIZE 24.0f
// Half the player size.
#define HALF (PLAYER_SIZE / 2.0f)
// Player speed in pixels per second.
#define SPEED 240.0f

// Player state, saved and loaded as one struct.
static save_data_t state;
// Last save or load result.
static const char *status = "press F5 to save, F9 to load";

/**
 * @brief Reset the state to a fresh game
 *
 * @param none
 * @return none
 */
static void reset_state(void) {
  state.pos = (Vector2){(float)SCREEN_W / 2.0f, (float)SCREEN_H / 2.0f};
  state.score = 0;
  state.level = 1;
  status = "reset";
}

/**
 * @brief Move the player inside the window
 *
 * @param dt seconds since the last frame
 * @return none
 */
static void update_player(float dt) {
  float dx = (float)(IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT));
  dx -= (float)(IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT));
  float dy = (float)(IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN));
  dy -= (float)(IsKeyDown(KEY_W) || IsKeyDown(KEY_UP));
  state.pos.x = Clamp(state.pos.x + dx * SPEED * dt, HALF, SCREEN_W - HALF);
  state.pos.y = Clamp(state.pos.y + dy * SPEED * dt, HALF, SCREEN_H - HALF);
}

/**
 * @brief Read the save, load and reset keys
 *
 * @param none
 * @return none
 */
static void update_keys(void) {
  if (IsKeyPressed(KEY_F5))
    status = save_write(SAVE_PATH, &state) ? "saved" : "save failed";
  if (IsKeyPressed(KEY_F9))
    status = save_read(SAVE_PATH, &state) ? "loaded" : "no valid save";
  if (IsKeyPressed(KEY_R))
    reset_state();
}

/**
 * @brief Advance one frame
 *
 * @param none
 * @return none
 */
static void update(void) {
  float dt = GetFrameTime();
  update_player(dt);
  state.score += 1;
  update_keys();
}

/**
 * @brief Draw the state and the key hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("pos %.0f,%.0f  score %d  level %d", state.pos.x,
                      state.pos.y, state.score, state.level),
           10, 10, 16, DARKGRAY);
  DrawText(status, 10, 30, 16, GRAY);
  DrawText("WASD move   F5 save   F9 load   R reset", 10, 50, 16, GRAY);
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
  DrawRectangle((int)(state.pos.x - HALF), (int)(state.pos.y - HALF),
                (int)PLAYER_SIZE, (int)PLAYER_SIZE, MAROON);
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x17: Save and Load");
  SetTargetFPS(60);
  reset_state();
  loop();
  CloseWindow();
  return 0;
}
