/**
 * @file game.c
 * @brief A gradient shown plain, ordered-dithered and error-diffused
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
#include "dither.h"
#include "raylib.h"
#include <math.h>

// Image size in pixels.
#define IMG 64
// Four-color palette.
static const Color PAL[] = {{20, 20, 30, 255},
                            {150, 30, 40, 255},
                            {240, 150, 40, 255},
                            {245, 240, 220, 255}};
// Palette size.
#define PAL_N (int)(sizeof(PAL) / sizeof(PAL[0]))

// Source, ordered and diffused images.
static Color src[IMG * IMG];
static Color ordered[IMG * IMG];
static Color fs[IMG * IMG];
// Textures for the three views.
static Texture2D t0, t1, t2;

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
 * @brief Ordered-dither the source
 *
 * @param none
 * @return none
 */
static void make_ordered(void) {
  for (int y = 0; y < IMG; ++y)
    for (int x = 0; x < IMG; ++x)
      ordered[y * IMG + x] =
          quantize_dither(PAL, PAL_N, src[y * IMG + x], x, y);
}

/**
 * @brief Error-diffuse the source
 *
 * @param none
 * @return none
 */
static void make_fs(void) { diffuse(PAL, PAL_N, src, fs, IMG, IMG); }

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
 * @brief Draw the three textures side by side
 *
 * @param none
 * @return none
 */
static void draw_row(void) {
  DrawTextureEx(t0, (Vector2){8, 60}, 0.0f, 4.0f, WHITE);
  DrawTextureEx(t1, (Vector2){272, 60}, 0.0f, 4.0f, WHITE);
  DrawTextureEx(t2, (Vector2){536, 60}, 0.0f, 4.0f, WHITE);
}

/**
 * @brief Label the three images
 *
 * @param none
 * @return none
 */
static void draw_labels(void) {
  DrawText("original", 8, 32, 16, GRAY);
  DrawText("ordered dither", 272, 32, 16, GRAY);
  DrawText("error diffusion", 536, 32, 16, GRAY);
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
  draw_row();
  draw_labels();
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

/**
 * @brief Build the three images and textures
 *
 * @param none
 * @return none
 */
static void game_init(void) {
  make_src();
  make_ordered();
  make_fs();
  t0 = to_texture(src), t1 = to_texture(ordered), t2 = to_texture(fs);
}

/**
 * @brief Open the window and build the textures
 *
 * @param none
 * @return none
 */
static void setup(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x71: Dithering");
  game_init();
  SetTargetFPS(60);
}

int game_run(void) {
  setup();
  loop();
  UnloadTexture(t0), UnloadTexture(t1), UnloadTexture(t2);
  CloseWindow();
  return 0;
}
