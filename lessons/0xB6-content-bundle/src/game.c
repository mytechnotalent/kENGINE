/**
 * @file game.c
 * @brief The Lesson 0xB6 demo window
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

#include "bundle.h"
#include "game.h"
#include "pack.h"
#include "pack_io.h"
#include "raylib.h"

// Title shown at the top of the window.
#define TITLE "Content Bundle"
// Key help shown at the bottom.
#define KEYS "Esc quit"

// Package file written and read by this demo.
#define PACK_PATH "build/bundle.kpk"

// Files to bundle.
static const char *const files[] = {"items.txt", "enemies.txt", "sfx/shot.ogg"};
// Number of files.
#define FILES ((int)(sizeof(files) / sizeof(files[0])))

// The bundle read back from disk, and the text of one entry.
static pack_t loaded;
static char enemies[256];

/**
 * @brief Bundle the files, save the bundle and load it again
 *
 * @param none
 * @return none
 */
static void setup(void) {
  static pack_t built;
  pack_init(&built);
  for (int i = 0; i < FILES; ++i)
    bundle_add_file(&built, files[i], TextFormat("assets/%s", files[i]));
  if (pack_save(&built, PACK_PATH) && pack_load(&loaded, PACK_PATH))
    bundle_get_text(&loaded, "enemies.txt", enemies, sizeof(enemies));
}

/**
 * @brief Draw one directory row
 *
 * @param i entry index
 * @return none
 */
static void draw_entry(int i) {
  const pack_entry_t *e = pack_get(&loaded, i);
  int y = 110 + i * 34;
  DrawText(e->name, 40, y, 20, DARKGRAY);
  DrawText(TextFormat("offset %d", (int)e->offset), 260, y, 20, GRAY);
  DrawText(TextFormat("%d bytes", (int)e->size), 460, y, 20, MAROON);
}

/**
 * @brief Draw the directory and the text of one entry
 *
 * @param none
 * @return none
 */
static void draw_body(void) {
  for (int i = 0; i < loaded.count; ++i)
    draw_entry(i);
  DrawText("enemies.txt says:", 40, 270, 20, DARKGRAY);
  DrawText(enemies, 40, 300, 20, MAROON);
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
    draw();
  }
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0xB6");
  setup();
  loop();
  CloseWindow();
  return 0;
}
