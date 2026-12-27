/**
 * @file game.c
 * @brief Lesson 0xA5: the application icon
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
#include "icon.h"
#include "raylib.h"

// Screen size of one icon pixel.
#define ZOOM 5

// The icon.
static icon_t ic;
// Whether the file was loaded.
static bool loaded;

/**
 * @brief Draw the icon pixel by pixel, five times as large
 *
 * @param none
 * @return none
 */
static void draw_icon(void) {
  for (int y = 0; y < ic.h; ++y)
    for (int x = 0; x < ic.w; ++x)
      DrawRectangle(60 + x * ZOOM, 90 + y * ZOOM, ZOOM, ZOOM,
                    icon_get(&ic, x, y));
}

/**
 * @brief Draw the size of the icon, or what went wrong
 *
 * @param none
 * @return none
 */
static void draw_status(void) {
  const char *text =
      loaded ? TextFormat("%d x %d = %d pixels", ic.w, ic.h, icon_count(&ic))
             : "assets/icon.png is missing";
  DrawText(text, 430, 120, 20, DARKGRAY);
  DrawText("Esc quit", 430, 380, 16, GRAY);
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
  DrawText("Icon", 60, 30, 36, MAROON);
  draw_icon();
  draw_status();
  EndDrawing();
}

/**
 * @brief Run until the window closes
 *
 * @param none
 * @return none
 */
static void loop(void) {
  while (!WindowShouldClose())
    draw();
}

/**
 * @brief Load the icon and give it to the window
 *
 * @param none
 * @return none
 */
static void init_icon(void) {
  icon_init(&ic, 1, 1);
  loaded = icon_load(&ic, "assets/icon.png");
  if (loaded)
    SetWindowIcon(icon_image(&ic));
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0xA5: Icon");
  init_icon();
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
