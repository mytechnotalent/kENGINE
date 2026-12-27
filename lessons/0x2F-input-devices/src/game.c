/**
 * @file game.c
 * @brief One logical input state from several devices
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
#include "inputdev.h"
#include "raylib.h"
#include <math.h>

// Stick radius on screen.
#define STICK_R 80.0f
// Center of the stick widget.
#define STICK_X 200.0f
#define STICK_Y 200.0f
// Deadzone step per key press.
#define DEAD_STEP 0.05f

// Stick deadzone, adjustable.
static float dead = 0.25f;

/**
 * @brief Read the left stick from a gamepad, or WASD
 *
 * @param none
 * @return raw stick vector
 */
static Vector2 raw_stick(void) {
  if (IsGamepadAvailable(0))
    return (Vector2){GetGamepadAxisMovement(0, GAMEPAD_AXIS_LEFT_X),
                     GetGamepadAxisMovement(0, GAMEPAD_AXIS_LEFT_Y)};
  return (Vector2){axis_from(IsKeyDown(KEY_D), IsKeyDown(KEY_A)),
                   axis_from(IsKeyDown(KEY_S), IsKeyDown(KEY_W))};
}

/**
 * @brief Draw the stick base and knob
 *
 * @param s corrected stick
 * @return none
 */
static void draw_stick(Vector2 s) {
  DrawCircleLines((int)STICK_X, (int)STICK_Y, STICK_R, GRAY);
  DrawCircle((int)(STICK_X + s.x * STICK_R), (int)(STICK_Y + s.y * STICK_R),
             12.0f, MAROON);
}

/**
 * @brief Draw four gamepad face buttons
 *
 * @param none
 * @return none
 */
static void draw_buttons(void) {
  bool pads[4] = {IsGamepadButtonDown(0, GAMEPAD_BUTTON_RIGHT_FACE_DOWN),
                  IsGamepadButtonDown(0, GAMEPAD_BUTTON_RIGHT_FACE_RIGHT),
                  IsGamepadButtonDown(0, GAMEPAD_BUTTON_RIGHT_FACE_LEFT),
                  IsGamepadButtonDown(0, GAMEPAD_BUTTON_RIGHT_FACE_UP)};
  for (int i = 0; i < 4; ++i)
    DrawCircle(380 + i * 40, 200, 14.0f, pads[i] ? MAROON : LIGHTGRAY);
}

/**
 * @brief Draw the mouse position and wheel
 *
 * @param none
 * @return none
 */
static void draw_mouse(void) {
  Vector2 m = GetMousePosition();
  DrawCircleLines((int)m.x, (int)m.y, 10.0f, BLUE);
  DrawText(TextFormat("wheel %.1f", GetMouseWheelMove()), 560, 240, 16, GRAY);
}

/**
 * @brief Draw the stick, buttons and mouse widgets
 *
 * @param s corrected stick
 * @return none
 */
static void draw_widgets(Vector2 s) {
  draw_stick(s);
  draw_buttons();
  draw_mouse();
}

/**
 * @brief Draw the values and the hints
 *
 * @param s corrected stick
 * @return none
 */
static void draw_hud(Vector2 s) {
  DrawText(TextFormat("stick %.2f %.2f  deadzone %.2f", s.x, s.y, dead), 20, 20,
           16, DARKGRAY);
  DrawText(TextFormat("gamepad: %s",
                      IsGamepadAvailable(0) ? GetGamepadName(0) : "none"),
           20, 40, 16, GRAY);
  DrawText("WASD stick  up/down deadzone  Esc quit", 20, 320, 16, GRAY);
}

/**
 * @brief Read the deadzone keys
 *
 * @param none
 * @return none
 */
static void update(void) {
  if (IsKeyPressed(KEY_UP))
    dead = fminf(dead + DEAD_STEP, 0.9f);
  if (IsKeyPressed(KEY_DOWN))
    dead = fmaxf(dead - DEAD_STEP, 0.0f);
}

/**
 * @brief Draw one frame
 *
 * @param none
 * @return none
 */
static void draw(void) {
  Vector2 s = stick_deadzone(raw_stick().x, raw_stick().y, dead);
  BeginDrawing();
  ClearBackground(RAYWHITE);
  draw_widgets(s);
  draw_hud(s);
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x2F: Input Devices");
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
