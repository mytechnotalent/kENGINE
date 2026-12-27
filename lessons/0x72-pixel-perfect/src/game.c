/**
 * @file game.c
 * @brief Low-resolution art upscaled, integer or stretched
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
#include "fit.h"
#include "raylib.h"

// Art resolution.
#define ART_W 160
#define ART_H 90

// The low-resolution target.
static RenderTexture2D target;
// Integer scaling on.
static bool integer = true;

/**
 * @brief Draw the little scene
 *
 * @param none
 * @return none
 */
static void art_shapes(void) {
  DrawCircle(80, 40, 14, GOLD);
  DrawRectangle(0, 66, ART_W, 24, DARKGREEN);
  DrawRectangle(24, 54, 14, 14, MAROON);
  DrawRectangle(110, 58, 20, 10, DARKBLUE);
  DrawText("PX", 66, 16, 10, DARKGRAY);
}

/**
 * @brief Draw the art at its native resolution
 *
 * @param none
 * @return none
 */
static void draw_art(void) {
  BeginTextureMode(target);
  ClearBackground(SKYBLUE);
  art_shapes();
  EndTextureMode();
}

/**
 * @brief Destination rectangle for the current mode
 *
 * @param none
 * @return rectangle
 */
static Rectangle dst_rect(void) {
  if (integer) {
    fit_t f = fit_integer(ART_W, ART_H, GetScreenWidth(), GetScreenHeight());
    return (Rectangle){(float)f.x, (float)f.y, (float)f.w, (float)f.h};
  }
  return (Rectangle){0, 0, (float)GetScreenWidth(), (float)GetScreenHeight()};
}

/**
 * @brief Draw the target to the window
 *
 * @param none
 * @return none
 */
static void present(void) {
  Rectangle src = {0, 0, ART_W, -(float)ART_H};
  DrawTexturePro(target.texture, src, dst_rect(), (Vector2){0}, 0.0f, WHITE);
}

/**
 * @brief Toggle integer scaling
 *
 * @param none
 * @return none
 */
static void update_keys(void) {
  if (IsKeyPressed(KEY_I))
    integer = !integer;
}

/**
 * @brief Draw the mode and the scale
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  fit_t f = fit_integer(ART_W, ART_H, GetScreenWidth(), GetScreenHeight());
  DrawText(TextFormat("%s  integer scale %d", integer ? "integer" : "stretch",
                      f.scale),
           10, 10, 16, RAYWHITE);
  DrawText("I: toggle scaling   Esc quit", 10, 30, 16, LIGHTGRAY);
}

/**
 * @brief Draw one frame
 *
 * @param none
 * @return none
 */
static void draw(void) {
  draw_art();
  BeginDrawing();
  ClearBackground(BLACK);
  present();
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
    update_keys();
    draw();
  }
}

/**
 * @brief Open the window and create the native target
 *
 * @param none
 * @return none
 */
static void setup(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x72: Pixel Perfect");
  target = LoadRenderTexture(ART_W, ART_H);
  SetTextureFilter(target.texture, TEXTURE_FILTER_POINT);
  SetTargetFPS(60);
}

int game_run(void) {
  setup();
  loop();
  UnloadRenderTexture(target);
  CloseWindow();
  return 0;
}
