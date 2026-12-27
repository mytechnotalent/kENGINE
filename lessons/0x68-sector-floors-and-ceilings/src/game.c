/**
 * @file game.c
 * @brief A side view of gravity over changing sector heights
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
 * FROM, CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS
 * IN THE SOFTWARE.
 */

#include "game.h"
#include "body.h"
#include "raylib.h"
#include "raymath.h"

// Number of sector columns across the window.
#define COLS 8
// Pixels per world unit.
#define SCALE 40.0f
// Ground line in pixels.
#define GROUND ((float)SCREEN_H - 30.0f)
// Player half width and speed.
#define HALF 10.0f
#define SPEED 260.0f

// Sector heights across the window: a room, a raised floor and a low ceiling.
static const bounds_t SECTORS[COLS] = {{0, 4}, {0, 4},    {1, 4},    {1, 4},
                                       {0, 4}, {0, 2.4f}, {0, 2.4f}, {0, 4}};
// Player horizontal position.
static float px = 40.0f;
// Player body.
static body_t body;

/**
 * @brief Sector under the player
 *
 * @param none
 * @return bounds
 */
static bounds_t sector_at(void) {
  int i = (int)(px / ((float)SCREEN_W / (float)COLS));
  i = i < 0 ? 0 : (i >= COLS ? COLS - 1 : i);
  return SECTORS[i];
}

/**
 * @brief Read the keys and move
 *
 * @param dt seconds since the last frame
 * @return none
 */
static void update_player(float dt) {
  float d = (float)(IsKeyDown(KEY_D) - IsKeyDown(KEY_A));
  px = Clamp(px + d * SPEED * dt, HALF, (float)SCREEN_W - HALF);
  if (IsKeyPressed(KEY_SPACE))
    body_jump(&body);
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
  body_step(&body, sector_at(), dt);
}

/**
 * @brief Screen y of a world height
 *
 * @param h height
 * @return pixel row
 */
static float screen_y(float h) { return GROUND - h * SCALE; }

/**
 * @brief Draw one sector column
 *
 * @param i column index
 * @return none
 */
static void draw_sector(int i) {
  float w = (float)SCREEN_W / (float)COLS;
  bounds_t s = SECTORS[i];
  DrawRectangle((int)((float)i * w), (int)screen_y(s.ceil), (int)w,
                (int)((s.ceil - s.floor) * SCALE), SKYBLUE);
  DrawRectangle((int)((float)i * w), (int)screen_y(s.floor), (int)w, 4,
                DARKGRAY);
}

/**
 * @brief Draw the sectors and the ground
 *
 * @param none
 * @return none
 */
static void draw_world(void) {
  for (int i = 0; i < COLS; ++i)
    draw_sector(i);
  DrawLine(0, (int)GROUND, SCREEN_W, (int)GROUND, DARKGRAY);
}

/**
 * @brief Draw the player square
 *
 * @param none
 * @return none
 */
static void draw_player(void) {
  DrawRectangle((int)(px - HALF), (int)screen_y(body.z + BODY_HEIGHT),
                (int)(2 * HALF), (int)(BODY_HEIGHT * SCALE), MAROON);
}

/**
 * @brief Draw the body's height and vertical speed
 *
 * @param none
 * @return none
 */
static void draw_body(void) {
  DrawText(TextFormat("z %.2f  vz %.2f  %s", body.z, body.vz,
                      body.grounded ? "grounded" : "air"),
           10, 10, 16, DARKGRAY);
}

/**
 * @brief Draw the body state
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  bounds_t s = sector_at();
  draw_body();
  DrawText(TextFormat("sector floor %.1f  ceil %.1f", s.floor, s.ceil), 10, 30,
           16, GRAY);
  DrawText("A/D move  Space jump  Esc quit", 10, 50, 16, GRAY);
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
  draw_world();
  draw_player();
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x68: Heights");
  body = (body_t){0.0f, 0.0f, false};
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
