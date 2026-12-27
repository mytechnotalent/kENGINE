/**
 * @file game.c
 * @brief Moving a square from keyboard and gamepad together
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
#include "padmap.h"
#include "raylib.h"
#include "raymath.h"

// Movement speed in pixels per second.
#define SPEED 300.0f
// Dead zone for the stick.
#define DEAD 0.2f
// Square half size.
#define HALF 16.0f

// Every action source.
static const binding_t BINDINGS[] = {{0, SRC_KEY, 0}, {0, SRC_STICK_X, 0},
                                     {1, SRC_KEY, 1}, {1, SRC_STICK_Y, 0},
                                     {2, SRC_KEY, 2}, {2, SRC_TRIGGER, 0}};
// Number of bindings.
#define BIND_N (int)(sizeof(BINDINGS) / sizeof(BINDINGS[0]))

// Raw device state.
static raw_t raw;
// Final action values.
static mapped_t mapped;
// Square center.
static Vector2 square = {400, 200};

/**
 * @brief Read the keyboard into the raw sources
 *
 * @param none
 * @return none
 */
static void read_keys(void) {
  raw.keys[0] = (float)(IsKeyDown(KEY_D) - IsKeyDown(KEY_A));
  raw.keys[1] = (float)(IsKeyDown(KEY_S) - IsKeyDown(KEY_W));
  raw.keys[2] = IsKeyDown(KEY_SPACE) ? 1.0f : 0.0f;
}

/**
 * @brief Read the pad's axes into the raw sources
 *
 * @param none
 * @return none
 */
static void read_axes(void) {
  raw.stick.x = GetGamepadAxisMovement(0, GAMEPAD_AXIS_LEFT_X);
  raw.stick.y = GetGamepadAxisMovement(0, GAMEPAD_AXIS_LEFT_Y);
  raw.trigger = GetGamepadAxisMovement(0, GAMEPAD_AXIS_RIGHT_TRIGGER);
}

/**
 * @brief Read the gamepad into the raw sources
 *
 * @param none
 * @return none
 */
static void read_pad(void) {
  raw.stick = (Vector2){0};
  raw.trigger = -1.0f;
  if (IsGamepadAvailable(0))
    read_axes();
}

/**
 * @brief Move the square by the mapped value
 *
 * @param dt seconds
 * @return none
 */
static void move_square(float dt) {
  square.x = Clamp(square.x + mapped.value[0] * SPEED * dt, HALF,
                   (float)SCREEN_W - HALF);
  square.y = Clamp(square.y + mapped.value[1] * SPEED * dt, HALF,
                   (float)SCREEN_H - HALF);
}

/**
 * @brief Merge inputs and move the square
 *
 * @param none
 * @return none
 */
static void update(void) {
  float dt = GetFrameTime();
  read_keys(), read_pad();
  map_actions(&mapped, BINDINGS, BIND_N, &raw, DEAD);
  move_square(dt);
}

/**
 * @brief Draw one action bar
 *
 * @param i action index
 * @param name label
 * @return none
 */
static void draw_bar(int i, const char *name) {
  float v = mapped.value[i];
  DrawText(name, 10, 60 + i * 40, 16, DARKGRAY);
  DrawRectangle(90, 64 + i * 40, (int)(fabsf(v) * 200.0f), 10,
                v < 0.0f ? MAROON : DARKGREEN);
}

/**
 * @brief Draw the action bars
 *
 * @param none
 * @return none
 */
static void draw_bars(void) {
  const char *names[] = {"move x", "move y", "fire"};
  for (int i = 0; i < 3; ++i)
    draw_bar(i, names[i]);
}

/**
 * @brief Draw the moved square
 *
 * @param none
 * @return none
 */
static void draw_square(void) {
  DrawRectangle((int)(square.x - HALF), (int)(square.y - HALF), (int)(2 * HALF),
                (int)(2 * HALF), ORANGE);
}

/**
 * @brief Draw the square and the bars
 *
 * @param none
 * @return none
 */
static void draw(void) {
  BeginDrawing();
  ClearBackground(RAYWHITE);
  draw_square();
  DrawText("WASD / left stick move   Space / trigger fire", 10, 10, 16, GRAY);
  draw_bars();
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x7A: Gamepad");
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
