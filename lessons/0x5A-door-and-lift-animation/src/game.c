/**
 * @file game.c
 * @brief A proximity door and a lift driven by movers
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
#include "mover.h"
#include "raylib.h"
#include "raymath.h"
#include <math.h>

// Door and lift positions on screen.
#define DOOR_X 600
#define LIFT_X 200
// Screen row of the floor line and height of the doorway.
#define FLOOR_Y (SCREEN_H - 28)
#define DOOR_H 120.0f
// Trigger distances.
#define DOOR_NEAR 80.0f
#define LIFT_NEAR 60.0f
// Player speed and size.
#define SPEED 260.0f
#define HALF 12.0f

// The door and lift.
static mover_t door;
static mover_t lift;
// Player center x.
static float player_x = 400.0f;

/**
 * @brief Move the player left and right
 *
 * @param dt seconds since the last frame
 * @return none
 */
static void update_player(float dt) {
  float d = (float)(IsKeyDown(KEY_D) - IsKeyDown(KEY_A));
  player_x = Clamp(player_x + d * SPEED * dt, HALF, (float)SCREEN_W - HALF);
}

/**
 * @brief Trigger and advance both movers
 *
 * @param dt seconds since the last frame
 * @return none
 */
static void update_movers(float dt) {
  if (fabsf(player_x - DOOR_X) < DOOR_NEAR)
    mover_trigger(&door);
  if (fabsf(player_x - LIFT_X) < LIFT_NEAR)
    mover_trigger(&lift);
  mover_update(&door, dt);
  mover_update(&lift, dt);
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
  update_movers(dt);
}

/**
 * @brief Draw the lift platform
 *
 * @param none
 * @return none
 */
static void draw_lift(void) {
  int h = (int)lift.height;
  DrawRectangle(LIFT_X - 40, FLOOR_Y - h, 80, h, DARKBLUE);
}

/**
 * @brief Draw the sliding door
 *
 * @param none
 * @return none
 */
static void draw_door(void) {
  int top = FLOOR_Y - (int)DOOR_H;
  int slab = (int)(DOOR_H * (1.0f - mover_fraction(&door)));
  DrawRectangle(DOOR_X - 15, top, 30, slab, MAROON);
  DrawRectangleLines(DOOR_X - 15, top, 30, (int)DOOR_H, DARKGRAY);
}

/**
 * @brief Draw the player square
 *
 * @param none
 * @return none
 */
static void draw_player(void) {
  DrawRectangle((int)(player_x - HALF), FLOOR_Y - 24, (int)(2 * HALF),
                (int)(2 * HALF), ORANGE);
}

/**
 * @brief Draw the floor, movers and player
 *
 * @param none
 * @return none
 */
static void draw_scene(void) {
  DrawLine(0, FLOOR_Y, SCREEN_W, FLOOR_Y, LIGHTGRAY);
  draw_lift();
  draw_door();
  draw_player();
}

/**
 * @brief Draw the mover states and the hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("door %s %.0f", mover_state_name(&door), door.height), 10,
           10, 16, DARKGRAY);
  DrawText(TextFormat("lift %s %.0f", mover_state_name(&lift), lift.height), 10,
           30, 16, DARKGRAY);
  DrawText("A/D move   Esc quit", 10, 50, 16, GRAY);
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
 * @brief Configure the movers and the frame cap
 *
 * @param none
 * @return none
 */
static void game_init(void) {
  mover_init(&door, 0.0f, DOOR_H, 200.0f, 1.5f);
  mover_init(&lift, 20.0f, 140.0f, 100.0f, 0.5f);
  SetTargetFPS(60);
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x5A: Doors and Lifts");
  game_init();
  loop();
  CloseWindow();
  return 0;
}
