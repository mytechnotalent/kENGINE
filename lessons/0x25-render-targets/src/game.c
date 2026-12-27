/**
 * @file game.c
 * @brief Drawing a scene into a low-resolution target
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
#include "layout.h"
#include "raylib.h"
#include <math.h>

// Off-screen target size in pixels.
#define RT_W 320
#define RT_H 180

// The off-screen target.
static RenderTexture2D target;
// Seconds since start.
static float t;
// Bilinear scaling on.
static bool smooth;

/**
 * @brief Draw six moving boxes
 *
 * @param none
 * @return none
 */
static void draw_boxes(void) {
  for (int i = 0; i < 6; ++i) {
    int x = 20 + i * 48;
    int y = 40 + (int)(sinf(t + (float)i) * 12.0f);
    DrawRectangle(x, y, 24, 24, (Color){(unsigned char)(40 * i), 80, 160, 255});
  }
}

/**
 * @brief Draw the moving orb
 *
 * @param none
 * @return none
 */
static void draw_orb(void) {
  float x = 160.0f + 80.0f * cosf(t);
  float y = 90.0f + 40.0f * sinf(t);
  DrawCircle((int)x, (int)y, 20.0f, BLUE);
  DrawCircleLines((int)x, (int)y, 20.0f, DARKBLUE);
}

/**
 * @brief Draw the whole low-resolution scene
 *
 * @param none
 * @return none
 */
static void draw_scene(void) {
  DrawText("low res", 8, 8, 10, MAROON);
  draw_boxes();
  draw_orb();
}

/**
 * @brief Render the scene into the target texture
 *
 * @param none
 * @return none
 */
static void draw_target(void) {
  BeginTextureMode(target);
  ClearBackground(RAYWHITE);
  draw_scene();
  EndTextureMode();
}

/**
 * @brief Draw the target scaled to the window
 *
 * @param none
 * @return none
 */
static void draw_view(void) {
  Rectangle src = {0, 0, (float)RT_W, -(float)RT_H};
  Rectangle dst = layout_fit(RT_W, RT_H, GetScreenWidth(), GetScreenHeight());
  DrawTexturePro(target.texture, src, dst, (Vector2){0, 0}, 0.0f, WHITE);
}

/**
 * @brief Draw the target size and the key hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("target %dx%d -> %dx%d (%.1fx)", RT_W, RT_H,
                      GetScreenWidth(), GetScreenHeight(),
                      (float)GetScreenWidth() / (float)RT_W),
           10, 10, 16, DARKGRAY);
  DrawText("T: filter   Esc: quit", 10, 30, 16, GRAY);
}

/**
 * @brief Draw one frame
 *
 * @param none
 * @return none
 */
static void draw(void) {
  draw_target();
  BeginDrawing();
  ClearBackground(BLACK);
  draw_view();
  draw_hud();
  EndDrawing();
}

/**
 * @brief Toggle the texture filter on T
 *
 * @param none
 * @return none
 */
static void update_filter(void) {
  if (!IsKeyPressed(KEY_T))
    return;
  smooth = !smooth;
  SetTextureFilter(target.texture,
                   smooth ? TEXTURE_FILTER_BILINEAR : TEXTURE_FILTER_POINT);
}

/**
 * @brief Advance time and read keys
 *
 * @param none
 * @return none
 */
static void update(void) {
  t += GetFrameTime();
  update_filter();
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
 * @brief Open the window and create the render target
 *
 * @param none
 * @return none
 */
static void setup(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x25: Targets");
  target = LoadRenderTexture(RT_W, RT_H);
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
