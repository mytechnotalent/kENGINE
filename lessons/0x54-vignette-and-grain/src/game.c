/**
 * @file game.c
 * @brief Grain and vignette applied to a CPU image every frame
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
#include "film.h"
#include "raylib.h"
#include <math.h>

// Image size in pixels, half the window.
#define W 400
#define H 225

// Base image.
static Image base;
// Working copy with the effect applied.
static Image work;
// GPU copy.
static Texture2D tex;
// Grain and vignette amounts.
static float grain = 0.25f;
static float vignette = 1.2f;
// Frame counter, drives the grain.
static int frame;

/**
 * @brief Paint one pixel of the base image
 *
 * @param img image
 * @param x column
 * @param y row
 * @return none
 */
static void base_pixel(Image *img, int x, int y) {
  float d = hypotf((float)x - 200.0f, (float)y - 112.0f);
  Color c = {(unsigned char)(x % 256), (unsigned char)(y % 256),
             (unsigned char)(255 - x / 2), 255};
  if (d < 80.0f)
    c = ORANGE;
  ImageDrawPixel(img, x, y, c);
}

/**
 * @brief Build the base image
 *
 * @param none
 * @return image
 */
static Image make_base(void) {
  Image img = GenImageColor(W, H, BLANK);
  for (int y = 0; y < H; ++y)
    for (int x = 0; x < W; ++x)
      base_pixel(&img, x, y);
  return img;
}

/**
 * @brief Apply the effect to one pixel
 *
 * @param src source image
 * @param dst destination image
 * @param x column
 * @param y row
 * @return none
 */
static void apply_pixel(const Image *src, Image *dst, int x, int y) {
  Vector2 uv = {(float)x / (float)W, (float)y / (float)H};
  Color c = GetImageColor(*src, x, y);
  ImageDrawPixel(dst, x, y, film_apply(c, uv, frame, grain, vignette));
}

/**
 * @brief Fill the working image for this frame and advance
 *
 * @param none
 * @return none
 */
static void apply_frame(void) {
  for (int y = 0; y < H; ++y)
    for (int x = 0; x < W; ++x)
      apply_pixel(&base, &work, x, y);
  ++frame;
}

/**
 * @brief Push the working image to the GPU
 *
 * @param none
 * @return none
 */
static void upload_frame(void) { UpdateTexture(tex, work.data); }

/**
 * @brief Read the toggle keys
 *
 * @param none
 * @return none
 */
static void update_keys(void) {
  if (IsKeyPressed(KEY_G))
    grain = grain > 0.0f ? 0.0f : 0.25f;
  if (IsKeyPressed(KEY_V))
    vignette = vignette > 0.0f ? 0.0f : 1.2f;
}

/**
 * @brief Draw the grain and vignette readouts
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("grain %.2f  vignette %.1f", grain, vignette), 10, 10, 16,
           DARKGRAY);
  DrawText("G: grain  V: vignette  Esc quit", 10, 30, 16, GRAY);
}

/**
 * @brief Draw the image and the HUD
 *
 * @param none
 * @return none
 */
static void draw(void) {
  BeginDrawing();
  ClearBackground(RAYWHITE);
  DrawTextureEx(tex, (Vector2){0, 0}, 0.0f, 2.0f, WHITE);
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
    apply_frame();
    upload_frame();
    draw();
  }
}

/**
 * @brief Load the base image and its texture
 *
 * @param none
 * @return none
 */
static void load(void) {
  base = make_base();
  work = ImageCopy(base);
  tex = LoadTextureFromImage(work);
  SetTargetFPS(60);
}

/**
 * @brief Free the texture and the images
 *
 * @param none
 * @return none
 */
static void unload(void) {
  UnloadTexture(tex);
  UnloadImage(work);
  UnloadImage(base);
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x54: Film");
  load();
  loop();
  unload();
  CloseWindow();
  return 0;
}
