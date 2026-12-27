/**
 * @file game.c
 * @brief A scene shaken by trauma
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
#include "shake.h"
#include "raylib.h"
#include "rlgl.h"

// Maximum offset in pixels and rotation in degrees.
#define OFFSET 24.0f
#define ANGLE 2.0f
// Trauma lost per second.
#define DECAY 1.5f

// Shake state.
static shake_t shake;

/**
 * @brief Draw the scene that gets shaken
 *
 * @param none
 * @return none
 */
static void draw_world(void) {
  DrawRectangle(60, 60, 160, 90, LIGHTGRAY);
  DrawCircle(400, 225, 70, ORANGE);
  DrawTriangle((Vector2){560, 120}, (Vector2){520, 220}, (Vector2){620, 220},
               SKYBLUE);
  DrawText("shake me", 340, 60, 20, DARKGRAY);
  DrawLine(40, 360, 760, 360, MAROON);
}

/**
 * @brief Shift the view and turn it about the middle of the window
 *
 * @param o offset in pixels
 * @return none
 */
static void apply_shake(Vector2 o) {
  float cx = SCREEN_W / 2.0f, cy = SCREEN_H / 2.0f;
  rlTranslatef(cx + o.x, cy + o.y, 0.0f);
  rlRotatef(shake_angle(&shake), 0, 0, 1);
  rlTranslatef(-cx, -cy, 0.0f);
}

/**
 * @brief Draw the world under the shake transform
 *
 * @param none
 * @return none
 */
static void draw_shaken(void) {
  rlPushMatrix();
  apply_shake(shake_offset(&shake));
  draw_world();
  rlPopMatrix();
}

/**
 * @brief Read the shake and reset keys
 *
 * @param none
 * @return none
 */
static void update_keys(void) {
  if (IsKeyPressed(KEY_SPACE))
    shake_add(&shake, 0.6f);
  if (IsKeyPressed(KEY_R))
    shake.trauma = 0.0f;
}

/**
 * @brief Draw one labeled bar
 *
 * @param label text
 * @param v value 0..1
 * @param y top in pixels
 * @return none
 */
static void bar(const char *label, float v, int y) {
  DrawText(label, 10, y, 16, DARKGRAY);
  DrawRectangle(80, y, (int)(v * 200.0f), 10, MAROON);
}

/**
 * @brief Draw the trauma and amount bars
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  bar("trauma", shake.trauma, 380);
  bar("amount", shake_amount(&shake), 400);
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
  draw_shaken();
  draw_hud();
  DrawText("Space: shake  R: reset  Esc quit", 250, 390, 16, GRAY);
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
    shake_update(&shake, GetFrameTime());
    update_keys();
    draw();
  }
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x56: Screen Shake");
  shake_init(&shake, DECAY, OFFSET, ANGLE);
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
