/**
 * @file game.c
 * @brief The Lesson 0xA8 demo window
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

#include "anim.h"
#include "game.h"
#include "raylib.h"
#include "sheet.h"

// Title shown at the top of the window.
#define TITLE "Animation Tags"
// Key help shown at the bottom.
#define KEYS "1 idle  2 walk  3 hurt (once)  Space stop  Esc quit"

// Side of one cell in pixels.
#define CELL 32
// Cells per row, one row per tag.
#define COLUMNS 4
// Size on screen compared with the sheet.
#define ZOOM 5

// The sheet, its picture and the animation.
static sheet_t sh;
static Texture2D tex;
static anim_t an;

/**
 * @brief Paint one 32x32 figure whose feet move with the frame
 *
 * @param img sheet image
 * @param i cell index
 * @return none
 */
static void paint_cell(Image *img, int i) {
  static const Color colors[] = {SKYBLUE, LIME, ORANGE};
  int x = i % COLUMNS * CELL, y = i / COLUMNS * CELL, step = i % COLUMNS;
  int lift = i / COLUMNS == 1 ? step % 2 * 3 : step / 2;
  ImageDrawRectangle(img, x + 10, y + 6 + lift, 12, 16, colors[i / COLUMNS]);
  ImageDrawRectangle(img, x + 9 + step, y + 22 + lift, 4, 8 - lift, DARKGRAY);
  ImageDrawRectangle(img, x + 19 - step, y + 22 + lift, 4, 8 - lift, DARKGRAY);
}

/**
 * @brief Build the sheet picture in memory
 *
 * @param none
 * @return none
 */
static void paint_sheet(void) {
  Image img = GenImageColor(COLUMNS * CELL, 3 * CELL, BLANK);
  for (int i = 0; i < 3 * COLUMNS; ++i)
    paint_cell(&img, i);
  tex = LoadTextureFromImage(img);
  UnloadImage(img);
}

/**
 * @brief Start a tag from its first frame
 *
 * @param tag tag index
 * @return none
 */
static void start(int tag) {
  anim_init(&an, &sh, tag);
  anim_play(&an);
}

/**
 * @brief Describe the sheet and start the idle tag
 *
 * @param none
 * @return none
 */
static void setup(void) {
  paint_sheet();
  sheet_init(&sh, CELL, CELL, COLUMNS, 3 * COLUMNS);
  sheet_add_tag(&sh, "idle", 0, 4, 4.0f, true);
  sheet_add_tag(&sh, "walk", 4, 4, 12.0f, true);
  sheet_add_tag(&sh, "hurt", 8, 4, 8.0f, false);
  start(0);
}

/**
 * @brief Read the keys and advance the animation
 *
 * @param none
 * @return none
 */
static void update(void) {
  for (int tag = 0; tag < sh.tag_count; ++tag)
    if (IsKeyPressed(KEY_ONE + tag))
      start(tag);
  if (IsKeyPressed(KEY_SPACE))
    anim_stop(&an);
  anim_update(&an, GetFrameTime());
}

/**
 * @brief Draw the whole sheet with a box around the current frame
 *
 * @param src rectangle of the current frame
 * @return none
 */
static void draw_sheet(Rectangle src) {
  DrawTextureEx(tex, (Vector2){440, 110}, 0.0f, 2.0f, WHITE);
  DrawRectangleLines(440, 110, tex.width * 2, tex.height * 2, LIGHTGRAY);
  DrawRectangleLinesEx((Rectangle){440 + src.x * 2, 110 + src.y * 2,
                                   src.width * 2, src.height * 2},
                       2, MAROON);
}

/**
 * @brief Draw the tag, frame and time
 *
 * @param none
 * @return none
 */
static void draw_status(void) {
  const char *name = sh.tags[an.tag].name;
  const char *state = anim_playing(&an) ? "playing" : "stopped";
  DrawText(TextFormat("%s  frame %d", name, anim_frame(&an)), 40, 340, 20,
           DARKGRAY);
  DrawText(TextFormat("%s  time %.2f s", state, an.time), 40, 370, 20, GRAY);
}

/**
 * @brief Draw the current frame large, the sheet and the status
 *
 * @param none
 * @return none
 */
static void draw_body(void) {
  Rectangle src = sheet_rect(&sh, anim_frame(&an));
  Rectangle dst = {120, 120, CELL * ZOOM, CELL * ZOOM};
  DrawTexturePro(tex, src, dst, (Vector2){0, 0}, 0.0f, WHITE);
  draw_sheet(src);
  draw_status();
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
  DrawText(TITLE, 40, 24, 36, MAROON);
  draw_body();
  DrawText(KEYS, 40, 416, 16, GRAY);
  EndDrawing();
}

/**
 * @brief Run the game loop until the window closes
 *
 * @param none
 * @return none
 */
static void loop(void) {
  SetTargetFPS(60);
  while (!WindowShouldClose()) {
    update();
    draw();
  }
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0xA8");
  setup();
  loop();
  UnloadTexture(tex);
  CloseWindow();
  return 0;
}
