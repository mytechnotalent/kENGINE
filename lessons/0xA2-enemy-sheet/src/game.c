/**
 * @file game.c
 * @brief Lesson 0xA2: animate an enemy sheet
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
#include "raylib.h"
#include "sheet.h"

// assets/imp.png: 4 columns of 256x256 frames, 8 frames.
static sheet_t sh;
// The sheet image.
static Texture2D tex;
// The tag being played and the seconds since it started.
static int tag;
static float seconds;

/**
 * @brief Play a tag from its first frame
 *
 * @param name tag name
 * @return none
 */
static void play(const char *name) {
  tag = sheet_find(&sh, name);
  seconds = 0.0f;
}

/**
 * @brief Choose a tag and let time pass
 *
 * @param none
 * @return none
 */
static void update(void) {
  seconds += GetFrameTime();
  if (IsKeyPressed(KEY_ONE))
    play("idle");
  if (IsKeyPressed(KEY_TWO))
    play("walk");
}

/**
 * @brief Draw the whole sheet at a third of its size, the current frame framed
 *
 * @param frame frame number
 * @return none
 */
static void draw_sheet(int frame) {
  Rectangle r = sheet_rect(&sh, frame);
  DrawTextureEx(tex, (Vector2){20, 100}, 0.0f, 1.0f / 3.0f, WHITE);
  DrawRectangleLines(20 + (int)r.x / 3, 100 + (int)r.y / 3, 85, 85, MAROON);
}

/**
 * @brief Draw the current frame at full size
 *
 * @param frame frame number
 * @return none
 */
static void draw_enemy(int frame) {
  DrawTextureRec(tex, sheet_rect(&sh, frame), (Vector2){460, 90}, WHITE);
  DrawText(TextFormat("%s   frame %d", sh.tags[tag].name, frame), 500, 350, 20,
           DARKGRAY);
}

/**
 * @brief Draw one frame
 *
 * @param none
 * @return none
 */
static void draw(void) {
  int frame = sheet_frame(&sh, tag, seconds);
  BeginDrawing();
  ClearBackground(RAYWHITE);
  draw_sheet(frame), draw_enemy(frame);
  DrawText("Enemy Sheet   1 idle   2 walk", 20, 30, 30, MAROON);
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
 * @brief Describe the sheet with the numbers in assets/imp.json
 *
 * @param none
 * @return none
 */
static void init_sheet(void) {
  sheet_init(&sh, 256, 256, 4, 8);
  sheet_add_tag(&sh, "idle", 0, 4, 5.0f, true);
  sheet_add_tag(&sh, "walk", 4, 4, 8.0f, true);
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0xA2: Enemy Sheet");
  tex = LoadTexture("assets/imp.png");
  init_sheet(), SetTargetFPS(60);
  loop();
  UnloadTexture(tex), CloseWindow();
  return 0;
}
