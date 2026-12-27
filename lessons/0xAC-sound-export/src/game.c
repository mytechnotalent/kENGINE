/**
 * @file game.c
 * @brief The Lesson 0xAC demo window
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
#include "raylib.h"
#include "soundfx.h"

// Title shown at the top of the window.
#define TITLE "Sound Export"
// Key help shown at the bottom.
#define KEYS "Esc quit"

// The sound manifest.
static sfx_manifest_t fx;

/**
 * @brief Build the manifest
 *
 * @param none
 * @return none
 */
static void build_manifest(void) {
  sfx_init(&fx);
  sfx_add(&fx, "shot", "assets/sfx/shot.ogg");
  sfx_add(&fx, "hit", "assets/sfx/hit.ogg");
  sfx_add(&fx, "pickup", "assets/sfx/pickup.ogg");
  sfx_add(&fx, "door", "assets/sfx/door.ogg");
}

/**
 * @brief Draw one slot
 *
 * @param i slot index
 * @return none
 */
static void draw_slot(int i) {
  int y = 110 + i * 34;
  bool ok = sfx_file_ok(fx.slots[i].path);
  DrawText(fx.slots[i].name, 40, y, 20, DARKGRAY);
  DrawText(fx.slots[i].path, 160, y, 20, DARKGRAY);
  DrawText(ok ? "OGG file" : "missing or not OGG", 500, y, 20,
           ok ? DARKGREEN : MAROON);
}

/**
 * @brief Draw every slot and the verdict
 *
 * @param none
 * @return none
 */
static void draw_body(void) {
  for (int i = 0; i < fx.count; ++i)
    draw_slot(i);
  bool ok = sfx_valid(&fx);
  DrawText(ok ? "manifest: ok" : "manifest: bad", 40, 300, 20,
           ok ? DARKGREEN : MAROON);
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0xAC");
  build_manifest();
  loop();
  CloseWindow();
  return 0;
}
