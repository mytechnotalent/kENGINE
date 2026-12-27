/**
 * @file game.c
 * @brief Drawing a wrapped paragraph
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
#include "atlas.h"
#include "textlayout.h"
#include "raylib.h"
#include "raymath.h"

// Screen pixels per atlas pixel.
#define SCALE 2.0f
// Line spacing in pixels.
#define LINE_H 24
// Width step per key press.
#define WIDTH_STEP 20
// Smallest and largest wrap width.
#define WIDTH_MIN 80
#define WIDTH_MAX (SCREEN_W - 40)

// Text being laid out.
static const char *TEXT =
    "The renderer takes a string and a width and decides where the lines "
    "break. Greedy wrapping fills each line with as many words as fit, then "
    "starts the next. A word longer than the line is broken in the middle, "
    "and a newline always ends a line. Measuring is a function pointer, so "
    "the same layout code works with any font.";
// Current wrap width in pixels.
static int wrap_width = 400;
// Current alignment.
static int align;
// Wrapped lines.
static layout_t lay;
// Our own glyph atlas from Lesson 0x2E.
static atlas_t font;

/**
 * @brief Measure a byte range with our glyph atlas
 *
 * @param text source
 * @param len bytes
 * @param user the atlas_t to measure with
 * @return width in pixels
 */
static int measure_text(const char *text, int len, void *user) {
  const atlas_t *a = user;
  return (int)(atlas_measure(a, text, len) * SCALE);
}

/**
 * @brief Recompute the wrapped lines
 *
 * @param none
 * @return none
 */
static void relayout(void) {
  layout_wrap(&lay, TEXT, wrap_width, measure_text, &font);
}

/**
 * @brief Left x for a line of a given width
 *
 * @param w line width
 * @return x in pixels
 */
static int align_x(int w) {
  if (align == 1)
    return (SCREEN_W - w) / 2;
  if (align == 2)
    return SCREEN_W - w - 20;
  return 20;
}

/**
 * @brief Draw one wrapped line
 *
 * @param i line index
 * @return none
 */
static void draw_line(int i) {
  const line_t *l = &lay.lines[i];
  const char *s = TEXT + l->start;
  float x = (float)align_x(measure_text(s, l->len, &font));
  Vector2 pen = {x, 90.0f + (float)(i * LINE_H)};
  atlas_text(&font, s, l->len, pen, SCALE, DARKGRAY);
}

/**
 * @brief Draw every wrapped line
 *
 * @param none
 * @return none
 */
static void draw_lines(void) {
  for (int i = 0; i < lay.count; ++i)
    draw_line(i);
}

/**
 * @brief Change the wrap width with the left and right keys
 *
 * @param none
 * @return none
 */
static void update_width(void) {
  int d = (int)(IsKeyPressed(KEY_RIGHT) - IsKeyPressed(KEY_LEFT)) * WIDTH_STEP;
  wrap_width = (int)Clamp((float)(wrap_width + d), WIDTH_MIN, WIDTH_MAX);
}

/**
 * @brief Read the keys and relayout
 *
 * @param none
 * @return none
 */
static void update(void) {
  update_width();
  if (IsKeyPressed(KEY_A))
    align = (align + 1) % 3;
  relayout();
}

/**
 * @brief Draw the width, the guide box and the hint
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("width %d   lines %d", wrap_width, lay.count), 20, 20, 16,
           DARKGRAY);
  DrawRectangleLines(20, 80, wrap_width, lay.count * LINE_H + 8, LIGHTGRAY);
  DrawText("left/right: width   A: align   Esc: quit", 20, 400, 16, GRAY);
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
  draw_hud();
  draw_lines();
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
 * @brief Pack raylib's built-in font into our atlas
 *
 * @param none
 * @return true when every glyph fits
 */
static bool load_font(void) {
  Font source = GetFontDefault();
  if (!atlas_build(&font, source.glyphs, source.glyphCount))
    return false;
  atlas_upload(&font);
  return true;
}

/**
 * @brief Load the font and run until the window closes
 *
 * @param none
 * @return 0 on success, 1 when the font does not fit
 */
static int play(void) {
  bool ok = load_font();
  relayout();
  if (ok)
    loop();
  atlas_free(&font);
  return ok ? 0 : 1;
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x30: Text");
  SetTargetFPS(60);
  int code = play();
  CloseWindow();
  return code;
}
