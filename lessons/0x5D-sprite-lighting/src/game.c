/**
 * @file game.c
 * @brief Sprites tinted by an interpolated light grid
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
#include "lightgrid.h"
#include "raylib.h"
#include <math.h>

// Grid size in cells and cell size in pixels.
#define W 12
#define H 8
#define CELL 40
// Number of sprites.
#define COUNT 6

// Light levels, filled at startup.
static unsigned char LEVELS[W * H];
// The grid.
static lightgrid_t grid = {W, H, LEVELS};
// Interpolate between cells.
static bool smooth = true;
// Animation time.
static float t;

/**
 * @brief Fill the levels with a radial falloff
 *
 * @param none
 * @return none
 */
static void fill_levels(void) {
  for (int y = 0; y < H; ++y)
    for (int x = 0; x < W; ++x) {
      float d = hypotf((float)x - 6.0f, (float)y - 4.0f);
      float v = 255.0f * (1.0f - d / 8.0f);
      LEVELS[y * W + x] = (unsigned char)(v < 0.0f ? 0.0f : v);
    }
}

/**
 * @brief Draw the light grid as colored cells
 *
 * @param none
 * @return none
 */
static void draw_grid(void) {
  for (int y = 0; y < H; ++y)
    for (int x = 0; x < W; ++x)
      DrawRectangle(x * CELL, y * CELL, CELL, CELL,
                    light_tint(SKYBLUE, (float)LEVELS[y * W + x]));
}

/**
 * @brief Draw one moving sprite at its lit color
 *
 * @param i sprite index
 * @param time animation time in seconds
 * @return none
 */
static void draw_sprite(int i, float time) {
  Vector2 p = {6.0f + cosf(time + (float)i) * 4.0f,
               4.0f + sinf(time * 0.7f + (float)i) * 3.0f};
  float level = smooth ? light_bilinear(&grid, p)
                       : (float)light_cell(&grid, (int)p.x, (int)p.y);
  DrawCircleV((Vector2){p.x * CELL, p.y * CELL}, 12.0f,
              light_tint(MAROON, level));
}

/**
 * @brief Draw every sprite
 *
 * @param none
 * @return none
 */
static void draw_sprites(void) {
  for (int i = 0; i < COUNT; ++i)
    draw_sprite(i, t);
}

/**
 * @brief Draw the mode and the hint
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("lighting: %s", smooth ? "bilinear" : "nearest"), 10, 330,
           16, DARKGRAY);
  DrawText("L: toggle lighting   Esc quit", 10, 350, 16, GRAY);
}

/**
 * @brief Read the lighting key
 *
 * @param none
 * @return none
 */
static void update_keys(void) {
  if (IsKeyPressed(KEY_L))
    smooth = !smooth;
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
  draw_grid();
  draw_sprites();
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
    t += GetFrameTime();
    update_keys();
    draw();
  }
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x5D: Sprite Lighting");
  fill_levels();
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
