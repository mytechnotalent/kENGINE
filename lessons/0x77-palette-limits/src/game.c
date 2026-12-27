/**
 * @file game.c
 * @brief Showing an image and its palette-reduced twin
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
#include "limit.h"
#include "raylib.h"
#include <math.h>

// Image size in pixels.
#define IMG 64
// Number of palette entries.
#define PAL_N 16

// The palette.
static const Color PAL[PAL_N] = {
    {36, 40, 54, 255},    {200, 60, 60, 255},   {240, 140, 40, 255},
    {240, 220, 70, 255},  {80, 200, 80, 255},   {60, 180, 200, 255},
    {70, 100, 230, 255},  {160, 80, 220, 255},  {220, 80, 180, 255},
    {200, 200, 200, 255}, {140, 140, 140, 255}, {90, 90, 90, 255},
    {180, 100, 60, 255},  {40, 90, 60, 255},    {200, 170, 120, 255},
    {245, 240, 220, 255}};

// Source and working images.
static Color src[IMG * IMG];
static Color work[IMG * IMG];
// Textures for both views.
static Texture2D t0, t1;
// Metrics from the palette match.
static limit_stats_t stats;
// Whether the reduced view is shown.
static bool reduced;

/**
 * @brief Fill the source with a gradient and a disc
 *
 * @param none
 * @return none
 */
static void make_src(void) {
  for (int y = 0; y < IMG; ++y)
    for (int x = 0; x < IMG; ++x) {
      float d = hypotf((float)x - 20.0f, (float)y - 32.0f);
      src[y * IMG + x] = (Color){(unsigned char)(x * 4), (unsigned char)(y * 4),
                                 (unsigned char)(d < 20.0f ? 255 : 120), 255};
    }
}

/**
 * @brief Copy pixels into an image
 *
 * @param img image
 * @param px pixels
 * @return none
 */
static void fill_image(Image *img, const Color *px) {
  for (int y = 0; y < IMG; ++y)
    for (int x = 0; x < IMG; ++x)
      ImageDrawPixel(img, x, y, px[y * IMG + x]);
}

/**
 * @brief Upload a pixel array as a texture
 *
 * @param px pixels
 * @return texture
 */
static Texture2D to_texture(const Color *px) {
  Image img = GenImageColor(IMG, IMG, BLACK);
  fill_image(&img, px);
  Texture2D t = LoadTextureFromImage(img);
  UnloadImage(img);
  return t;
}

/**
 * @brief Rebuild the second view from the toggle
 *
 * @param none
 * @return none
 */
static void rebuild(void) {
  for (int i = 0; i < IMG * IMG; ++i)
    work[i] = reduced ? PAL[limit_nearest(PAL, PAL_N, src[i])] : src[i];
  UnloadTexture(t1);
  t1 = to_texture(work);
}

/**
 * @brief Toggle the reduction
 *
 * @param none
 * @return none
 */
static void update(void) {
  if (!IsKeyPressed(KEY_R))
    return;
  reduced = !reduced;
  rebuild();
}

/**
 * @brief Draw both views, the palette and the metrics
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  for (int i = 0; i < PAL_N; ++i)
    DrawRectangle(20 + i * 40, 380, 36, 36, PAL[i]);
  DrawText(TextFormat("off %d  used %d  mean %.1f  max %.1f", stats.off,
                      stats.used, stats.mean_err, stats.max_err),
           20, 50, 16, DARKGRAY);
  DrawText("R: reduce to palette   Esc quit", 20, 70, 16, GRAY);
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
  DrawTextureEx(t0, (Vector2){20, 100}, 0.0f, 4.0f, WHITE);
  DrawTextureEx(t1, (Vector2){300, 100}, 0.0f, 4.0f, WHITE);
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
 * @brief Open the window and build the images
 *
 * @param none
 * @return none
 */
static void setup(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x77: Palette Limits");
  make_src();
  stats = limit_analyze(src, IMG * IMG, PAL, PAL_N);
  t0 = to_texture(src), t1 = to_texture(src);
  SetTargetFPS(60);
}

int game_run(void) {
  setup();
  loop();
  UnloadTexture(t0), UnloadTexture(t1);
  CloseWindow();
  return 0;
}
