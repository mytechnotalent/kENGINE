/**
 * @file game.c
 * @brief A lava pattern animated by rotating its palette range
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
#include "cycle.h"
#include "raylib.h"
#include <string.h>

// Art size in index pixels.
#define ART 32
// Screen pixels per index pixel.
#define PX 8
// Palette entries.
#define PAL_N 16
// Entries in the animated range.
#define CYCLE_START 8
#define CYCLE_LEN 8
// Entries per second.
#define CYCLE_SPEED 6.0f

// Base palette bytes, never modified.
static unsigned char BASE[PAL_N * 4];
// Working palette, rebuilt from BASE each frame.
static unsigned char PAL[PAL_N * 4];
// The index art.
static unsigned char PX_ART[ART][ART];
// The animated ranges.
static cycles_t cyc;
// Seconds since start.
static float t;

/**
 * @brief The palette color at an index
 *
 * @param i index
 * @return color
 */
static Color at(int i) {
  unsigned char *p = &PAL[i * 4];
  return (Color){p[0], p[1], p[2], p[3]};
}

/**
 * @brief Fill the base palette: cool tones, then a hot lava ramp
 *
 * @param none
 * @return none
 */
/**
 * @brief Fill one palette entry
 *
 * @param i entry index
 * @return none
 */
static void fill_entry(int i) {
  unsigned char *p = &BASE[i * 4];
  p[0] = (unsigned char)(i < 8 ? 30 + i * 18 : 170 + (i - 8) * 10);
  p[1] = (unsigned char)(i < 8 ? 50 + i * 12 : 30 + (i - 8) * 18);
  p[2] = (unsigned char)(i < 8 ? 80 + i * 6 : 20);
  p[3] = 255;
}

/**
 * @brief Build the base palette
 *
 * @param none
 * @return none
 */
static void fill_palette(void) {
  for (int i = 0; i < PAL_N; ++i)
    fill_entry(i);
}

/**
 * @brief Fill the art with a bordered band pattern
 *
 * @param none
 * @return none
 */
static void fill_art(void) {
  for (int y = 0; y < ART; ++y)
    for (int x = 0; x < ART; ++x) {
      bool border = x < 2 || y < 2 || x >= ART - 2 || y >= ART - 2;
      PX_ART[y][x] =
          border ? 0 : (unsigned char)(CYCLE_START + (x / 2 + y) % CYCLE_LEN);
    }
}

/**
 * @brief Rebuild the palette from the base and the animation time
 *
 * @param none
 * @return none
 */
static void update(void) {
  t += GetFrameTime();
  memcpy(PAL, BASE, sizeof(PAL));
  cycles_apply(PAL, PAL_N, &cyc, t);
}

/**
 * @brief Draw the index art through the palette
 *
 * @param none
 * @return none
 */
static void draw_art(void) {
  for (int y = 0; y < ART; ++y)
    for (int x = 0; x < ART; ++x)
      DrawRectangle(40 + x * PX, 60 + y * PX, PX, PX, at(PX_ART[y][x]));
}

/**
 * @brief Draw the palette with the animated range outlined
 *
 * @param none
 * @return none
 */
static void draw_palette(void) {
  for (int i = 0; i < PAL_N; ++i)
    DrawRectangle(40 + i * 40, 340, 36, 36, at(i));
  DrawRectangleLines(40 + CYCLE_START * 40, 340, CYCLE_LEN * 40 - 4, 36,
                     MAROON);
}

/**
 * @brief Draw the hint
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText("The lava band is one index image: only its palette range moves", 40,
           30, 16, GRAY);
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
  draw_art();
  draw_palette();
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
 * @brief Set up the palette, art and animated range
 *
 * @param none
 * @return none
 */
static void game_init(void) {
  fill_palette();
  fill_art();
  cycles_init(&cyc);
  cycles_add(&cyc, CYCLE_START, CYCLE_LEN, CYCLE_SPEED);
  memcpy(PAL, BASE, sizeof(PAL));
  SetTargetFPS(60);
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x76: Cycling");
  game_init();
  loop();
  CloseWindow();
  return 0;
}
