/**
 * @file game.c
 * @brief A paintable CPU image uploaded to a GPU texture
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
#include "pixel.h"
#include "raylib.h"
#include <math.h>

// Canvas size in pixels.
#define IMG_SIZE 64
// On-screen magnification.
#define IMG_SCALE 5
// Canvas top-left corner on screen.
#define ORIGIN_X 40.0f
#define ORIGIN_Y 80.0f

// The editable image and its GPU copy.
static Image canvas;
static Texture2D tex;
// Bilinear filtering on.
static bool filter;

/**
 * @brief Write one RGBA pixel through the offset helper
 *
 * @param x column
 * @param y row
 * @param c color
 * @return none
 */
static void put_pixel(int x, int y, Color c) {
  int off = pixel_offset(x, y, IMG_SIZE, IMG_SIZE);
  if (off < 0)
    return;
  unsigned char *px = canvas.data;
  px[off] = c.r, px[off + 1] = c.g, px[off + 2] = c.b, px[off + 3] = c.a;
}

/**
 * @brief Paint the canvas with a color gradient
 *
 * @param none
 * @return none
 */
static void canvas_reset(void) {
  for (int y = 0; y < IMG_SIZE; ++y)
    for (int x = 0; x < IMG_SIZE; ++x)
      put_pixel(
          x, y,
          (Color){(unsigned char)(x * 4), (unsigned char)(y * 4), 128, 255});
}

/**
 * @brief Apply the current filter to the texture
 *
 * @param none
 * @return none
 */
static void apply_filter(void) {
  TextureFilter mode = filter ? TEXTURE_FILTER_BILINEAR : TEXTURE_FILTER_POINT;
  SetTextureFilter(tex, mode);
}

/**
 * @brief Whether a mouse button is held
 *
 * @param none
 * @return true for left or right
 */
static bool painting(void) {
  return IsMouseButtonDown(MOUSE_BUTTON_LEFT) ||
         IsMouseButtonDown(MOUSE_BUTTON_RIGHT);
}

/**
 * @brief Color for the held button
 *
 * @param none
 * @return erase color on right, paint color on left
 */
static Color paint_color(void) {
  if (IsMouseButtonDown(MOUSE_BUTTON_RIGHT))
    return RAYWHITE;
  return MAROON;
}

/**
 * @brief Paint the pixel under the mouse
 *
 * @param none
 * @return none
 */
static void paint(void) {
  if (!painting())
    return;
  Vector2 m = GetMousePosition();
  int x = (int)floorf((m.x - ORIGIN_X) / IMG_SCALE);
  int y = (int)floorf((m.y - ORIGIN_Y) / IMG_SCALE);
  put_pixel(x, y, paint_color());
}

/**
 * @brief Create the canvas image and upload it
 *
 * @param none
 * @return none
 */
static void canvas_init(void) {
  canvas = GenImageColor(IMG_SIZE, IMG_SIZE, RAYWHITE);
  canvas_reset();
  tex = LoadTextureFromImage(canvas);
  apply_filter();
}

/**
 * @brief Paint, upload and handle the keys
 *
 * @param none
 * @return none
 */
static void update(void) {
  paint();
  UpdateTexture(tex, canvas.data);
  if (IsKeyPressed(KEY_F))
    filter = !filter, apply_filter();
  if (IsKeyPressed(KEY_R))
    canvas_reset();
}

/**
 * @brief Draw the canvas and its outline
 *
 * @param none
 * @return none
 */
static void draw_canvas(void) {
  DrawTextureEx(tex, (Vector2){ORIGIN_X, ORIGIN_Y}, 0.0f, IMG_SCALE, WHITE);
  DrawRectangleLinesEx((Rectangle){ORIGIN_X, ORIGIN_Y,
                                   (float)IMG_SIZE * IMG_SCALE,
                                   (float)IMG_SIZE * IMG_SCALE},
                       1.0f, DARKGRAY);
}

/**
 * @brief Draw a cropped, rotated piece of the same texture
 *
 * @param none
 * @return none
 */
static void draw_sheet(void) {
  Rectangle src = {16.0f, 16.0f, 32.0f, 32.0f};
  Rectangle dst = {420.0f, 80.0f, 160.0f, 160.0f};
  DrawTexturePro(tex, src, dst, (Vector2){0, 0}, 30.0f, MAROON);
}

/**
 * @brief Draw the controls and the filter name
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText("draw: paint   right: erase   F: filter   R: reset", 10, 10, 16,
           GRAY);
  DrawText(TextFormat("filter: %s", filter ? "bilinear" : "point"), 10, 30, 16,
           DARKGRAY);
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
  draw_canvas();
  draw_sheet();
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x07: Textures");
  SetTargetFPS(60);
  canvas_init();
  loop();
  UnloadTexture(tex), UnloadImage(canvas), CloseWindow();
  return 0;
}
