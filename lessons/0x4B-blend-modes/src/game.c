/**
 * @file game.c
 * @brief Comparing GPU and CPU blend modes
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
#include "blend.h"
#include "raylib.h"

// Modes cycled by the demo.
static const blend_mode_t MODES[] = {MIX_ALPHA, MIX_ADD, MIX_MULTIPLY};
// Source and destination colors for the swatches.
static const Color SRC = {200, 60, 60, 160};
static const Color DST = {60, 120, 200, 255};
// Current mode index.
static int mi;

/**
 * @brief The mode shown now
 *
 * @param none
 * @return mode
 */
static blend_mode_t mode(void) { return MODES[mi]; }

/**
 * @brief raylib blend mode for ours
 *
 * @param m blend mode
 * @return raylib mode
 */
static BlendMode rmode(blend_mode_t m) {
  if (m == MIX_ADD)
    return BLEND_ADDITIVE;
  if (m == MIX_MULTIPLY)
    return BLEND_MULTIPLIED;
  return BLEND_ALPHA;
}

/**
 * @brief Draw the background and a destination rectangle
 *
 * @param none
 * @return none
 */
static void draw_backdrop(void) {
  DrawRectangle(0, 0, SCREEN_W, SCREEN_H, RAYWHITE);
  DrawRectangle(40, 80, 240, 160, DST);
}

/**
 * @brief Color to hand to a blend mode; multiply wants it premultiplied
 *
 * @param m blend mode
 * @param c straight color
 * @return source color for the mode
 */
static Color source(blend_mode_t m, Color c) {
  if (m == MIX_NONE)
    return BLANK;
  return m == MIX_MULTIPLY ? blend_premultiply(c) : c;
}

/**
 * @brief Draw three overlapping circles with the GPU blend mode
 *
 * @param none
 * @return none
 */
static void draw_layers(void) {
  blend_mode_t m = mode();
  BeginBlendMode(rmode(m));
  DrawCircle(140, 150, 70, source(m, (Color){200, 60, 60, 160}));
  DrawCircle(220, 150, 70, source(m, (Color){60, 200, 90, 160}));
  DrawCircle(180, 210, 70, source(m, (Color){60, 90, 220, 160}));
  EndBlendMode();
}

/**
 * @brief Draw one swatch blended by the GPU
 *
 * @param m blend mode
 * @param y top edge
 * @return none
 */
static void draw_gpu(blend_mode_t m, int y) {
  DrawRectangle(390, y, 48, 40, DST);
  BeginBlendMode(rmode(m));
  DrawRectangle(390, y, 48, 40, source(m, SRC));
  EndBlendMode();
}

/**
 * @brief Draw one CPU swatch beside its GPU twin
 *
 * @param i mode index
 * @return none
 */
static void draw_swatch(int i) {
  blend_mode_t m = (blend_mode_t)i;
  int y = 80 + i * 50;
  DrawRectangle(340, y, 48, 40, blend_apply(m, source(m, SRC), DST));
  draw_gpu(m, y);
  DrawText(blend_name(m), 450, y + 10, 16, DARKGRAY);
}

/**
 * @brief Draw every swatch
 *
 * @param none
 * @return none
 */
static void draw_swatches(void) {
  DrawText("cpu   gpu", 345, 60, 16, DARKGRAY);
  for (int i = 0; i < (int)MIX_MODES; ++i)
    draw_swatch(i);
}

/**
 * @brief Read the blend key
 *
 * @param none
 * @return none
 */
static void update(void) {
  if (IsKeyPressed(KEY_B))
    mi = (mi + 1) % 3;
}

/**
 * @brief Draw the mode and the hint
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("gpu blend: %s", blend_name(mode())), 10, 10, 20,
           DARKGRAY);
  DrawText("B: next blend   Esc quit", 10, 40, 16, GRAY);
}

/**
 * @brief Draw one frame
 *
 * @param none
 * @return none
 */
static void draw(void) {
  BeginDrawing();
  draw_backdrop();
  draw_layers();
  draw_swatches();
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

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x4B: Blend Modes");
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
