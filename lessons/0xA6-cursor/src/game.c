/**
 * @file game.c
 * @brief Lesson 0xA6: a cursor with a hotspot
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

#include "cursor.h"
#include "game.h"
#include "raylib.h"

// Most dots kept on the screen.
#define DOTS 64

// The cursor and its image.
static cursor_t c;
static Texture2D tex;
// Places that were clicked, the oldest replaced first.
static Vector2 dots[DOTS];
static int clicks;

/**
 * @brief Follow the mouse and remember clicks
 *
 * @param none
 * @return none
 */
static void update(void) {
  Vector2 m = GetMousePosition();
  cursor_move(&c, (int)m.x, (int)m.y);
  cursor_clamp(&c, SCREEN_W, SCREEN_H);
  if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
    dots[clicks++ % DOTS] = (Vector2){(float)cursor_x(&c), (float)cursor_y(&c)};
}

/**
 * @brief Draw a dot at every remembered click
 *
 * @param none
 * @return none
 */
static void draw_dots(void) {
  for (int i = 0; i < DOTS && i < clicks; ++i)
    DrawCircleV(dots[i], 3.0f, MAROON);
}

/**
 * @brief Draw the arrow so that its hotspot lies on the pointed pixel
 *
 * @param none
 * @return none
 */
static void draw_cursor(void) {
  DrawTexture(tex, cursor_left(&c), cursor_top(&c), WHITE);
}

/**
 * @brief Draw one frame, the cursor on top of everything
 *
 * @param none
 * @return none
 */
static void draw(void) {
  BeginDrawing();
  ClearBackground(RAYWHITE);
  DrawText("Cursor", 320, 40, 36, MAROON);
  DrawText(TextFormat("pointing at %d, %d", c.x, c.y), 20, 380, 20, DARKGRAY);
  draw_dots(), draw_cursor();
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
 * @brief Load the arrow and hide the system cursor
 *
 * @param none
 * @return none
 */
static void init_cursor(void) {
  tex = LoadTexture("assets/cursor.png");
  cursor_init(&c, tex.width, tex.height, 2, 2);
  HideCursor();
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0xA6: Cursor");
  init_cursor();
  SetTargetFPS(60);
  loop();
  UnloadTexture(tex), CloseWindow();
  return 0;
}
