/**
 * @file game.c
 * @brief Four remapped variants of one index image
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
#include "remap.h"
#include "raylib.h"
#include <math.h>

// Sprite size in index pixels.
#define SPR 16
// Screen pixels per index pixel.
#define PX 6
// Palette entries.
#define PAL_N 8
// Seconds between palette rotations.
#define TICK 0.15f
// Variants shown.
#define VARIANTS 4

// Shared palette, rotated over time.
static Color BASE[PAL_N] = {{30, 30, 40, 255},   {200, 60, 60, 255},
                            {240, 140, 40, 255}, {240, 220, 70, 255},
                            {80, 200, 80, 255},  {60, 180, 200, 255},
                            {70, 100, 230, 255}, {200, 120, 200, 255}};
// The index art.
static unsigned char ART[SPR][SPR];
// One remap per variant.
static remap_t REMAPS[VARIANTS];
// Palette rotation timer.
static float timer;

/**
 * @brief Fill the index art with a banded disc
 *
 * @param none
 * @return none
 */
static void fill_art(void) {
  for (int y = 0; y < SPR; ++y)
    for (int x = 0; x < SPR; ++x) {
      float d = hypotf((float)x - 7.5f, (float)y - 7.5f);
      ART[y][x] = d < 7.0f ? (unsigned char)((x + y) % PAL_N) : 0;
    }
}

/**
 * @brief Set up the four remap variants
 *
 * @param none
 * @return none
 */
static void setup_remaps(void) {
  for (int i = 0; i < VARIANTS; ++i)
    remap_identity(&REMAPS[i], PAL_N);
  remap_swap(&REMAPS[1], 1, 4);
  remap_rotate(&REMAPS[2], 1, 5);
  remap_set(&REMAPS[3], 1, 7), remap_set(&REMAPS[3], 2, 6);
  remap_set(&REMAPS[3], 3, 5), remap_set(&REMAPS[3], 4, 3);
}

/**
 * @brief Rotate the shared palette left by one
 *
 * @param none
 * @return none
 */
static void rotate_palette(void) {
  Color first = BASE[1];
  for (int i = 1; i < PAL_N - 1; ++i)
    BASE[i] = BASE[i + 1];
  BASE[PAL_N - 1] = first;
}

/**
 * @brief Draw one variant of the art
 *
 * @param v variant index
 * @return none
 */
/**
 * @brief Draw one remapped sprite pixel
 *
 * @param v variant
 * @param x column
 * @param y row
 * @param ox sprite left
 * @return none
 */
static void draw_px(int v, int x, int y, int ox) {
  int idx = remap_get(&REMAPS[v], ART[y][x]);
  DrawRectangle(ox + x * PX, 80 + y * PX, PX, PX, BASE[idx % PAL_N]);
}

/**
 * Draw one remapped sprite
 *
 * @param v variant index
 * @return none
 */
static void draw_variant(int v) {
  int ox = 40 + v * 190;
  for (int y = 0; y < SPR; ++y)
    for (int x = 0; x < SPR; ++x)
      draw_px(v, x, y, ox);
  DrawText(TextFormat("remap %d", v), ox, 60, 16, GRAY);
}

/**
 * @brief Draw every variant
 *
 * @param none
 * @return none
 */
static void draw_variants(void) {
  for (int v = 0; v < VARIANTS; ++v)
    draw_variant(v);
}

/**
 * @brief Advance the palette animation
 *
 * @param none
 * @return none
 */
static void update(void) {
  timer += GetFrameTime();
  if (timer < TICK)
    return;
  timer = 0.0f;
  rotate_palette();
}

/**
 * @brief Draw the hint
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText("One index image, four remaps, one rotating palette   Esc quit", 10,
           10, 16, GRAY);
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
  draw_variants();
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
 * @brief Open the window and set up the art
 *
 * @param none
 * @return none
 */
static void setup(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x74: Palette Swap");
  fill_art();
  setup_remaps();
  SetTargetFPS(60);
}

int game_run(void) {
  setup();
  loop();
  CloseWindow();
  return 0;
}
