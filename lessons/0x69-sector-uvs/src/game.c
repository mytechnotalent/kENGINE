/**
 * @file game.c
 * @brief Comparing world-aligned and per-wall texture coordinates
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
#include "uvs.h"
#include "raylib.h"
#include <math.h>

// Pixels per world unit.
#define SCALE 60.0f
// Ground line in pixels.
#define GROUND ((float)SCREEN_H - 60.0f)
// Wall block width in pixels.
#define WALL_W 100
// Number of stepped wall segments.
#define SEGS 3
// Floor rise from one segment to the next, not a whole texture repeat.
#define STEP 0.4f
// Ceiling height of every segment.
#define TOP 4.0f

/**
 * @brief Screen y of a world height
 *
 * @param h height
 * @return pixel row
 */
static float screen_y(float h) { return GROUND - h * SCALE; }

/**
 * @brief Alternating band color for a V coordinate
 *
 * @param v texture coordinate
 * @return fill color
 */
static Color band_color(float v) {
  int k = (int)floorf(v * 4.0f) & 1;
  return k ? LIGHTGRAY : GRAY;
}

/**
 * @brief Draw one pixel row of a wall
 *
 * @param x left in pixels
 * @param y row
 * @param v texture coordinate
 * @return none
 */
static void draw_row(int x, int y, float v) {
  DrawRectangle(x, y, WALL_W, 1, band_color(v));
}

/**
 * @brief Fill the rows of a wall between two V values
 *
 * @param x left in pixels
 * @param y0 top row
 * @param rows count
 * @param v0 V at the top row
 * @param v1 V below the last row
 * @return none
 */
static void fill_rows(int x, int y0, int rows, float v0, float v1) {
  for (int r = 0; r < rows; ++r)
    draw_row(x, y0 + r, v0 + (v1 - v0) * (float)r / (float)rows);
}

/**
 * @brief Draw one stepped wall segment
 *
 * @param x left in pixels
 * @param bottom world bottom
 * @param top world top
 * @param aligned true to use world-aligned V
 * @return none
 */
static void draw_seg(int x, float bottom, float top, bool aligned) {
  wuv_t w = {{0, 0}, {1, 0}, bottom, top, 1.0f, {0, 0}};
  Vector2 uv[4];
  wall_uvs(uv, &w);
  float vb = aligned ? uv[0].y : 0.0f, vt = aligned ? uv[2].y : top - bottom;
  fill_rows(x, (int)screen_y(top), (int)((top - bottom) * SCALE), vt, vb);
}

/**
 * @brief Draw both walls
 *
 * @param none
 * @return none
 */
static void draw_scene(void) {
  DrawText("aligned", 40, 40, 20, DARKGRAY);
  DrawText("per wall", 420, 40, 20, DARKGRAY);
  for (int i = 0; i < SEGS; ++i) {
    draw_seg(40 + i * WALL_W, (float)i * STEP, TOP, true);
    draw_seg(420 + i * WALL_W, (float)i * STEP, TOP, false);
  }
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
  DrawText("World-aligned V lines up across steps; per-wall V restarts.", 10,
           SCREEN_H - 24, 16, GRAY);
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
    draw();
  }
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x69: Sector UVs");
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
