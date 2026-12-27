/**
 * @file game.c
 * @brief Comparing texture filter modes at several scales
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
#include "texsample.h"
#include "raylib.h"
#include <math.h>

// Texture size in pixels.
#define TEX 16
// Scales shown.
static const float SCALES[] = {4.0f, 2.0f, 1.0f, 0.5f, 0.25f, 0.125f};
// Number of scales.
#define SCALE_COUNT (int)(sizeof(SCALES) / sizeof(SCALES[0]))

// Size of one panel in pixels.
#define PANEL 100.0f
// Drift of the pattern in screen pixels per second.
#define DRIFT 6.0f

// The texture without smaller copies, and the same one with a mip chain.
static Texture2D plain, mipped;
// Current filter index.
static int mode;

/**
 * @brief Paint a pattern into the image
 *
 * @param img image
 * @return none
 */
static void paint(Image *img) {
  for (int y = 0; y < TEX; ++y)
    for (int x = 0; x < TEX; ++x)
      if ((x / 4 + y / 4) % 2)
        ImageDrawPixel(img, x, y, BLUE);
}

/**
 * @brief Build the test texture
 *
 * @param none
 * @return texture
 */
static Texture2D make_texture(void) {
  Image img = GenImageChecked(TEX, TEX, 2, 2, MAROON, RAYWHITE);
  paint(&img);
  Texture2D t = LoadTextureFromImage(img);
  UnloadImage(img);
  return t;
}

/**
 * @brief Apply the current filter mode
 *
 * @param none
 * @return none
 */
static void apply_filter(void) {
  static const TextureFilter MODES[] = {
      TEXTURE_FILTER_POINT, TEXTURE_FILTER_BILINEAR, TEXTURE_FILTER_TRILINEAR};
  SetTextureFilter(mode % 3 == 2 ? mipped : plain, MODES[mode % 3]);
}

/**
 * @brief Texture area that fills one panel at a scale, drifting with time
 *
 * @param scale screen pixels per texel
 * @return source rectangle in texels, larger than the texture when it repeats
 */
static Rectangle panel_source(float scale) {
  float slide = (float)GetTime() * DRIFT / scale;
  return (Rectangle){fmodf(slide, TEX), 0, PANEL / scale, PANEL / scale};
}

/**
 * @brief Label one panel with its scale and the level the sampler would pick
 *
 * @param scale screen pixels per texel
 * @param x left edge in pixels
 * @return none
 */
static void draw_label(float scale, int x) {
  int level = mode % 3 == 2 ? tex_mip_level(1.0f / scale) : 0;
  DrawText(TextFormat("%.3fx", scale), x, 265, 16, DARKGRAY);
  DrawText(TextFormat("mip %d", level), x, 285, 16, DARKGRAY);
}

/**
 * @brief Draw one scaled copy with its mip level
 *
 * @param i scale index
 * @return none
 */
static void draw_scale(int i) {
  Rectangle src = panel_source(SCALES[i]);
  float x = 40.0f + (float)i * 120.0f;
  Texture2D t = mode % 3 == 2 ? mipped : plain;
  DrawTexturePro(t, src, (Rectangle){x, 150, PANEL, PANEL}, (Vector2){0}, 0.0f,
                 WHITE);
  draw_label(SCALES[i], (int)x);
}

/**
 * @brief Draw every scaled copy
 *
 * @param none
 * @return none
 */
static void draw_scales(void) {
  for (int i = 0; i < SCALE_COUNT; ++i)
    draw_scale(i);
}

/**
 * @brief Read the filter key
 *
 * @param none
 * @return none
 */
static void update(void) {
  if (IsKeyPressed(KEY_F)) {
    ++mode;
    apply_filter();
  }
}

/**
 * @brief Draw the modes and the hint
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  static const char *NAMES[] = {"point", "bilinear", "trilinear"};
  DrawText(TextFormat("filter: %s", NAMES[mode % 3]), 10, 10, 20, DARKGRAY);
  DrawText("F: filter   Esc: quit", 10, 40, 16, GRAY);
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
  draw_scales();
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
 * @brief Open the window and load the texture
 *
 * @param none
 * @return none
 */
static void setup(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x43: Sampling");
  plain = make_texture(), mipped = make_texture();
  GenTextureMipmaps(&mipped);
  apply_filter();
  SetTargetFPS(60);
}

int game_run(void) {
  setup();
  loop();
  UnloadTexture(plain), UnloadTexture(mipped);
  CloseWindow();
  return 0;
}
