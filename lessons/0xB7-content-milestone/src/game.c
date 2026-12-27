/**
 * @file game.c
 * @brief The Lesson 0xB7 demo window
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

#include "content_load.h"
#include "game.h"
#include "pack_io.h"
#include "raylib.h"
#include "tooling.h"

// Title shown at the top of the window.
#define TITLE "Content Milestone"
// Key help shown at the bottom.
#define KEYS                                                                   \
  "Edit assets/content.txt and save  S ship build/content.kpk  Esc quit"

// Content file, relative to the lesson folder.
#define CONTENT_PATH "assets/content.txt"
// Package file written by the S key.
#define PACK_PATH "build/content.kpk"

// The pipeline and the answer to the last S key.
static tooling_t tool;
static const char *shipped = "not shipped yet";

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
 * @brief Send the file through the pipeline
 *
 * @param version version of the file
 * @return none
 */
static void reload(unsigned version) {
  char text[CONTENT_FILE_MAX];
  if (content_read_file(CONTENT_PATH, text, sizeof(text)))
    tooling_update(&tool, text, version);
}

/**
 * @brief Load the file for the first time
 *
 * @param none
 * @return none
 */
static void setup(void) {
  tooling_init(&tool);
  reload(file_version());
}

/**
 * @brief Write the package when content is ready
 *
 * @param none
 * @return none
 */
static void ship(void) {
  bool ok = tooling_ready(&tool) && pack_save(&tool.bundle, PACK_PATH);
  shipped = ok ? "shipped" : "could not ship";
}

/**
 * @brief Watch the file and the S key
 *
 * @param none
 * @return none
 */
static void update(void) {
  unsigned version = file_version();
  if (version != 0 && version != tool.reload.seen)
    reload(version);
  if (IsKeyPressed(KEY_S))
    ship();
}

/**
 * @brief Draw one row
 *
 * @param i row index
 * @return none
 */
static void draw_row(int i) {
  const content_entry_t *e = content_get(&tool.table, i);
  int y = 80 + i * 24;
  DrawText(content_kind_name(e->kind), 40, y, 20, MAROON);
  DrawText(e->name, 180, y, 20, DARKGRAY);
  DrawText(TextFormat("%d", e->value), 360, y, 20, DARKGRAY);
}

/**
 * @brief Draw the state of the pipeline
 *
 * @param none
 * @return none
 */
static void draw_status(void) {
  bool good = tool.reload.version == tool.reload.seen;
  const char *text = TextFormat("last try: %s, bad line %d",
                                tooling_error(&tool), tool.reload.bad_line);
  DrawText(text, 40, 340, 20, good ? DARKGREEN : MAROON);
  DrawText(TextFormat("reloads %d  package %s", tool.reload.reloads, shipped),
           40, 370, 20, DARKGRAY);
}

/**
 * @brief Draw the rows and the state
 *
 * @param none
 * @return none
 */
static void draw_body(void) {
  for (int i = 0; i < tool.table.count; ++i)
    draw_row(i);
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0xB7");
  setup();
  loop();
  CloseWindow();
  return 0;
}
