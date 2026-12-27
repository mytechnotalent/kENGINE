/**
 * @file game.c
 * @brief The Lesson 0xB4 demo window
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
#include "raylib.h"

// Title shown at the top of the window.
#define TITLE "Content Packaging"
// Key help shown at the bottom.
#define KEYS "Esc quit"

// The package; static because it is too large for the stack.
static pack_t bundle;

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
    pack_add(&bundle, GetFileName(path), bytes, (size_t)size);
  UnloadFileData(bytes);
}

/**
 * @brief Build the package from two files
 *
 * @param none
 * @return none
 */
static void build_pack(void) {
  pack_init(&bundle);
  add_file("assets/items.txt");
  add_file("assets/enemies.txt");
}

/**
 * @brief Draw one directory row
 *
 * @param i entry index
 * @return none
 */
static void draw_entry(int i) {
  const pack_entry_t *e = pack_get(&bundle, i);
  int y = 110 + i * 34;
  DrawText(e->name, 40, y, 20, DARKGRAY);
  DrawText(TextFormat("offset %d", (int)e->offset), 260, y, 20, GRAY);
  DrawText(TextFormat("%d bytes", (int)e->size), 460, y, 20, MAROON);
}

/**
 * @brief Draw the directory and the total
 *
 * @param none
 * @return none
 */
static void draw_body(void) {
  for (int i = 0; i < bundle.count; ++i)
    draw_entry(i);
  DrawText(
      TextFormat("data used: %d of %d bytes", (int)bundle.used, PACK_BYTES), 40,
      320, 20, DARKGRAY);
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0xB4");
  build_pack();
  loop();
  CloseWindow();
  return 0;
}
