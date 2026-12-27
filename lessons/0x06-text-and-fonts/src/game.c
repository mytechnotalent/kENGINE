/**
 * @file game.c
 * @brief Text input, measuring and the font atlas demo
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
#include "edit.h"
#include "raylib.h"

// Smallest and largest font size in pixels.
#define MIN_SIZE 10
#define MAX_SIZE 80
// Font size step per key press.
#define SIZE_STEP 5

// Text being edited.
static char line[EDIT_MAX + 1];
// Font size in pixels.
static int font_size = 40;
// Extra pixels between glyphs.
static int spacing = 2;

/**
 * @brief Apply the font size keys
 *
 * @param none
 * @return none
 */
static void style_step_size(void) {
  if (IsKeyPressed(KEY_UP) && font_size < MAX_SIZE)
    font_size += SIZE_STEP;
  if (IsKeyPressed(KEY_DOWN) && font_size > MIN_SIZE)
    font_size -= SIZE_STEP;
}

/**
 * @brief Apply the spacing keys
 *
 * @param none
 * @return none
 */
static void style_step_spacing(void) {
  if (IsKeyPressed(KEY_RIGHT))
    ++spacing;
  if (IsKeyPressed(KEY_LEFT) && spacing > 0)
    --spacing;
}

/**
 * @brief Append typed characters and handle backspace
 *
 * @param none
 * @return none
 */
static void update_text(void) {
  int c;
  while ((c = GetCharPressed()) > 0)
    edit_append(line, (char)c);
  if (IsKeyPressed(KEY_BACKSPACE))
    edit_backspace(line);
}

/**
 * @brief Read typing, clear and style keys
 *
 * @param none
 * @return none
 */
static void update(void) {
  update_text();
  if (IsKeyPressed(KEY_DELETE))
    edit_clear(line);
  style_step_size();
  style_step_spacing();
}

/**
 * @brief Draw the edited line and its measured width
 *
 * @param none
 * @return none
 */
static void draw_line(void) {
  Font f = GetFontDefault();
  DrawTextEx(f, line, (Vector2){20, 60}, (float)font_size, (float)spacing,
             MAROON);
  Vector2 size = MeasureTextEx(f, line, (float)font_size, (float)spacing);
  DrawText(TextFormat("width: %d px", (int)size.x), 20, 150, 16, DARKGRAY);
}

/**
 * @brief Draw the default font's texture atlas
 *
 * @param none
 * @return none
 */
static void draw_atlas(void) {
  Font f = GetFontDefault();
  float scale = 1.5f;
  DrawTextureEx(f.texture, (Vector2){590, 60}, 0.0f, scale, LIGHTGRAY);
  DrawText("default font atlas", 590,
           60 + (int)((float)f.texture.height * scale) + 4, 16, GRAY);
}

/**
 * @brief Draw the key hint
 *
 * @param none
 * @return none
 */
static void draw_hint(void) {
  DrawText("type   up/down: size   left/right: spacing   Del: clear", 10, 10,
           16, GRAY);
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
  draw_hint();
  draw_line();
  draw_atlas();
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x06: Text");
  SetTargetFPS(60);
  edit_clear(line);
  loop();
  CloseWindow();
  return 0;
}
