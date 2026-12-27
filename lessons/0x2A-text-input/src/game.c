/**
 * @file game.c
 * @brief An input field with a submitted history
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
#include "text.h"
#include "raylib.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

// Submitted lines kept.
#define HISTORY_MAX 8
// Field geometry in pixels.
#define FIELD_X 40
#define FIELD_Y 80
#define FIELD_W 400
#define FIELD_H 30
// Text size and padding.
#define TXT_SIZE 18
#define PAD 6

// Line being edited.
static text_t field;
// Submitted lines, used as a ring.
static char history[HISTORY_MAX][TEXT_MAX + 1];
// Lines submitted so far.
static int submitted;

/**
 * @brief Width of the text before the cursor
 *
 * @param t text
 * @param size font size
 * @return width in pixels
 */
static float prefix_width(const text_t *t, int size) {
  char tmp[TEXT_MAX + 1];
  memcpy(tmp, t->chars, (size_t)t->cursor);
  tmp[t->cursor] = '\0';
  return MeasureText(tmp, size);
}

/**
 * @brief Store the field in history and clear it
 *
 * @param none
 * @return none
 */
static void submit(void) {
  if (field.len == 0)
    return;
  snprintf(history[submitted % HISTORY_MAX], TEXT_MAX + 1, "%s", field.chars);
  ++submitted;
  text_init(&field);
}

/**
 * @brief Append typed characters
 *
 * @param none
 * @return none
 */
static void update_typing(void) {
  int c;
  while ((c = GetCharPressed()) > 0)
    if (c >= 32 && c < 127)
      text_insert(&field, (char)c);
}

/**
 * @brief Handle backspace and delete
 *
 * @param none
 * @return none
 */
static void update_edit(void) {
  if (IsKeyPressed(KEY_BACKSPACE))
    text_backspace(&field);
  if (IsKeyPressed(KEY_DELETE))
    text_delete(&field);
}

/**
 * @brief Handle the cursor keys through a table
 *
 * @param none
 * @return none
 */
static void update_cursor(void) {
  static const int KEYS[] = {KEY_LEFT, KEY_RIGHT, KEY_HOME, KEY_END};
  typedef void (*move_fn)(text_t *);
  static const move_fn MOVES[] = {text_left, text_right, text_home, text_end};
  for (int i = 0; i < 4; ++i)
    if (IsKeyPressed(KEYS[i]))
      MOVES[i](&field);
}

/**
 * @brief Read every input for one frame
 *
 * @param none
 * @return none
 */
static void update(void) {
  update_typing();
  update_edit();
  update_cursor();
  if (IsKeyPressed(KEY_ENTER))
    submit();
}

/**
 * @brief Draw the blinking caret
 *
 * @param none
 * @return none
 */
static void draw_caret(void) {
  if (fmodf(GetTime(), 1.0f) >= 0.5f)
    return;
  int cx = FIELD_X + PAD + (int)prefix_width(&field, TXT_SIZE);
  DrawLine(cx, FIELD_Y + 4, cx, FIELD_Y + FIELD_H - 4, MAROON);
}

/**
 * @brief Draw the field, its text and the blinking caret
 *
 * @param none
 * @return none
 */
static void draw_field(void) {
  DrawRectangle(FIELD_X, FIELD_Y, FIELD_W, FIELD_H, LIGHTGRAY);
  DrawRectangleLines(FIELD_X, FIELD_Y, FIELD_W, FIELD_H, DARKGRAY);
  DrawText(field.chars, FIELD_X + PAD, FIELD_Y + PAD, TXT_SIZE, DARKGRAY);
  draw_caret();
}

/**
 * @brief Draw the submitted lines, newest last
 *
 * @param none
 * @return none
 */
static void draw_history(void) {
  int shown = submitted < HISTORY_MAX ? submitted : HISTORY_MAX;
  for (int i = 0; i < shown; ++i) {
    int slot = (submitted - shown + i) % HISTORY_MAX;
    DrawText(history[slot], 40, 140 + i * 22, 18, GRAY);
  }
}

/**
 * @brief Draw the length, cursor and key hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("len %d  cursor %d", field.len, field.cursor), 40, 50, 16,
           DARKGRAY);
  DrawText("type  backspace/delete  arrows move  Enter submits  Esc quits", 40,
           320, 16, GRAY);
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
  draw_field();
  draw_history();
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x2A: Text Input");
  text_init(&field);
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
