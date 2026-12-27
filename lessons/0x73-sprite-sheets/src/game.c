/**
 * @file game.c
 * @brief Animating through sheet tags and showing the atlas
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
#include "sheet.h"
#include "raylib.h"

// Sheet layout: 8 frames of 32x32 in 4 columns.
#define FRAME 32
#define COLUMNS 4
#define FRAMES 8

// Sheet metadata.
static sheet_t sheet;
// Sheet texture.
static Texture2D tex;
// Current tag.
static int tag;
// Seconds since the tag started.
static float t;

/**
 * @brief Paint one frame of the atlas
 *
 * @param img image
 * @param i frame index
 * @return none
 */
static void frame_pixels(Image *img, int i) {
  int ox = (i % COLUMNS) * FRAME, oy = (i / COLUMNS) * FRAME;
  ImageDrawCircle(img, ox + 16, oy + 16, 12, (Color){200, 60, 60, 255});
  ImageDrawCircle(img, ox + 16, oy + 14 + i % 3, 5, GOLD);
}

/**
 * @brief Build the atlas image
 *
 * @param none
 * @return image
 */
static Image sheet_image(void) {
  Image img = GenImageColor(COLUMNS * FRAME, FRAMES / COLUMNS * FRAME, BLANK);
  for (int i = 0; i < FRAMES; ++i)
    frame_pixels(&img, i);
  return img;
}

/**
 * @brief Upload the atlas and release the image copy
 *
 * @param none
 * @return none
 */
static void load_texture(void) {
  Image img = sheet_image();
  tex = LoadTextureFromImage(img);
  UnloadImage(img);
}

/**
 * @brief Draw the current frame large
 *
 * @param none
 * @return none
 */
static void draw_actor(void) {
  Rectangle src = sheet_rect(&sheet, sheet_frame(&sheet, tag, t));
  Rectangle dst = {300, 80, 160, 160};
  DrawTexturePro(tex, src, dst, (Vector2){0}, 0.0f, WHITE);
}

/**
 * @brief Draw the atlas with the current cell outlined
 *
 * @param none
 * @return none
 */
static void draw_atlas(void) {
  DrawTextureEx(tex, (Vector2){40, 320}, 0.0f, 2.0f, LIGHTGRAY);
  Rectangle r = sheet_rect(&sheet, sheet_frame(&sheet, tag, t));
  DrawRectangleLinesEx(
      (Rectangle){40 + r.x * 2, 320 + r.y * 2, r.width * 2, r.height * 2}, 2.0f,
      MAROON);
}

/**
 * @brief Draw the tag list and the frame index
 *
 * @param none
 * @return none
 */
/**
 * @brief Draw one tag's line
 *
 * @param i tag index
 * @return none
 */
static void draw_tag(int i) {
  DrawText(TextFormat("%d %s %.0ffps %s", i + 1, sheet.tags[i].name,
                      sheet.tags[i].fps, sheet.tags[i].loop ? "loop" : "once"),
           10, 10 + i * 22, 16, i == tag ? MAROON : GRAY);
}

/**
 * @brief Draw the tag list and the current frame
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  for (int i = 0; i < sheet.tag_count; ++i)
    draw_tag(i);
  DrawText(TextFormat("frame %d", sheet_frame(&sheet, tag, t)), 10, 70, 16,
           DARKGRAY);
}

/**
 * @brief Advance time and read the tag keys
 *
 * @param none
 * @return none
 */
static void update(void) {
  t += GetFrameTime();
  if (IsKeyPressed(KEY_ONE))
    tag = 0, t = 0.0f;
  if (IsKeyPressed(KEY_TWO))
    tag = 1, t = 0.0f;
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
  draw_actor();
  draw_atlas();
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
 * @brief Open the window and build the sheet
 *
 * @param none
 * @return none
 */
static void setup(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x73: Sheets");
  sheet_init(&sheet, FRAME, FRAME, COLUMNS, FRAMES);
  sheet_add_tag(&sheet, "walk", 0, 4, 8.0f, true);
  sheet_add_tag(&sheet, "blink", 4, 2, 2.0f, true);
  load_texture();
  SetTargetFPS(60);
}

int game_run(void) {
  setup();
  loop();
  UnloadTexture(tex);
  CloseWindow();
  return 0;
}
