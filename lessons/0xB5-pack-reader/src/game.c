/**
 * @file game.c
 * @brief The Lesson 0xB5 demo window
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
#include "pack.h"
#include "pack_io.h"
#include "raylib.h"

// Title shown at the top of the window.
#define TITLE "Pack Reader"
// Key help shown at the bottom.
#define KEYS "Esc quit"

// Package file written and read by this demo.
#define PACK_PATH "build/content.kpk"

// The package built from files and the one read back from disk.
static pack_t built;
static pack_t loaded;
// Whether the file was written, and whether it was read back.
static bool saved;
static bool was_read;

/**
 * @brief Copy one file into the package
 *
 * @param path file path
 * @return none
 */
static void add_file(const char *path) {
  int size = 0;
  unsigned char *bytes = LoadFileData(path, &size);
  if (bytes != NULL)
    pack_add(&built, GetFileName(path), bytes, (size_t)size);
  UnloadFileData(bytes);
}

/**
 * @brief Build a package, save it and load it again
 *
 * @param none
 * @return none
 */
static void setup(void) {
  pack_init(&built);
  add_file("assets/items.txt");
  add_file("assets/enemies.txt");
  saved = pack_save(&built, PACK_PATH);
  was_read = pack_load(&loaded, PACK_PATH);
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
 * @brief Draw one result line
 *
 * @param label what was tried
 * @param ok result
 * @param y top
 * @return none
 */
static void draw_result(const char *label, bool ok, int y) {
  DrawText(label, 40, y, 20, DARKGRAY);
  DrawText(ok ? "yes" : "no", 260, y, 20, ok ? DARKGREEN : MAROON);
}

/**
 * @brief Draw the directory that came back from disk
 *
 * @param none
 * @return none
 */
static void draw_body(void) {
  for (int i = 0; i < loaded.count; ++i)
    draw_entry(i);
  DrawText(PACK_PATH, 40, 280, 20, DARKGRAY);
  draw_result("written to disk", saved, 310);
  draw_result("read back", was_read, 340);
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0xB5");
  setup();
  loop();
  CloseWindow();
  return 0;
}
