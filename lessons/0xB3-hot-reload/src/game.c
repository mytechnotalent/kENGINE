/**
 * @file game.c
 * @brief The Lesson 0xB3 demo window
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

#include "content.h"
#include "content_load.h"
#include "game.h"
#include "raylib.h"
#include "reload.h"

// Title shown at the top of the window.
#define TITLE "Hot Reload"
// Key help shown at the bottom.
#define KEYS "Edit assets/content.txt and save  R force a reload  Esc quit"

// Content file, relative to the lesson folder.
#define CONTENT_PATH "assets/content.txt"

// The table in use and its reload state.
static content_table_t table;
static reload_state_t state;

/**
 * @brief Version of the content file as it is now
 *
 * @param none
 * @return version, or 0 when there is no file
 */
static unsigned file_version(void) {
  if (!FileExists(CONTENT_PATH))
    return 0;
  return reload_stamp(GetFileModTime(CONTENT_PATH),
                      GetFileLength(CONTENT_PATH));
}

/**
 * @brief Read the file and offer it as a new version
 *
 * @param version version of the file
 * @return none
 */
static void reload(unsigned version) {
  char text[CONTENT_FILE_MAX];
  if (content_read_file(CONTENT_PATH, text, sizeof(text)))
    reload_apply(&state, &table, text, version);
}

/**
 * @brief Load the file for the first time
 *
 * @param none
 * @return none
 */
static void setup(void) {
  content_init(&table);
  reload_init(&state);
  reload(file_version());
}

/**
 * @brief Reload when the file changed or R is pressed
 *
 * @param none
 * @return none
 */
static void update(void) {
  unsigned version = file_version();
  if (IsKeyPressed(KEY_R))
    state.seen = 0;
  if (version != 0 && version != state.seen)
    reload(version);
}

/**
 * @brief Draw one row
 *
 * @param i row index
 * @return none
 */
static void draw_row(int i) {
  const content_entry_t *e = content_get(&table, i);
  int y = 90 + i * 26;
  DrawText(content_kind_name(e->kind), 40, y, 20, MAROON);
  DrawText(e->name, 180, y, 20, DARKGRAY);
  DrawText(TextFormat("%d", e->value), 360, y, 20, DARKGRAY);
}

/**
 * @brief Draw every row
 *
 * @param none
 * @return none
 */
static void draw_rows(void) {
  for (int i = 0; i < table.count; ++i)
    draw_row(i);
}

/**
 * @brief Draw the rows and the reload state
 *
 * @param none
 * @return none
 */
static void draw_body(void) {
  bool good = state.version == state.seen;
  draw_rows();
  DrawText(TextFormat("rows %d  reloads %d", state.loaded, state.reloads), 40,
           340, 20, DARKGRAY);
  DrawText(TextFormat("last try: %s, bad line %d", state.error, state.bad_line),
           40, 370, 20, good ? DARKGREEN : MAROON);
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0xB3");
  setup();
  loop();
  CloseWindow();
  return 0;
}
