/**
 * @file game.c
 * @brief The Lesson 0xAD demo window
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

#include "bank.h"
#include "game.h"
#include "loader.h"
#include "raylib.h"
#include "soundfx.h"

// Title shown at the top of the window.
#define TITLE "Sound Loading"
// Key help shown at the bottom.
#define KEYS "Esc quit"

// The manifest, the state of each slot and the sound data.
static sfx_manifest_t fx;
static sfx_loader_t ld;
static sfx_bank_t bank;

/**
 * @brief Name the sounds; the last file does not exist on purpose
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
  sfx_add(&fx, "ghost", "assets/sfx/ghost.ogg");
}

/**
 * @brief Open the audio device, then decode and upload every file
 *
 * @param none
 * @return none
 */
static void load_sounds(void) {
  InitAudioDevice();
  build_manifest();
  bank_decode(&bank, &fx, &ld);
  bank_upload(&bank, &ld);
}

/**
 * @brief Label for a status
 *
 * @param s status
 * @return label
 */
static const char *status_label(sfx_status_t s) {
  if (s == SFX_LOADED)
    return "loaded";
  return s == SFX_FAILED ? "failed" : "unloaded";
}

/**
 * @brief Draw one slot row
 *
 * @param i slot index
 * @return none
 */
static void draw_row(int i) {
  int y = 100 + i * 34;
  sfx_status_t s = loader_status(&ld, i);
  DrawText(fx.slots[i].name, 40, y, 20, DARKGRAY);
  DrawText(status_label(s), 200, y, 20, s == SFX_LOADED ? DARKGREEN : MAROON);
  DrawText(TextFormat("%.2f s", bank_seconds(&bank, i)), 360, y, 20, GRAY);
}

/**
 * @brief Release the sounds and the audio device
 *
 * @param none
 * @return none
 */
static void close_sounds(void) {
  bank_unload(&bank);
  CloseAudioDevice();
}

/**
 * @brief Draw the counts and the verdict
 *
 * @param none
 * @return none
 */
static void draw_status(void) {
  int good = loader_loaded_count(&ld), bad = loader_failed_count(&ld);
  const char *verdict = loader_ready(&ld) ? "ready" : "not ready";
  DrawText(TextFormat("loaded %d  failed %d", good, bad), 40, 300, 20,
           DARKGRAY);
  DrawText(verdict, 40, 330, 20, MAROON);
}

/**
 * @brief Draw every slot and the verdict
 *
 * @param none
 * @return none
 */
static void draw_body(void) {
  for (int i = 0; i < fx.count; ++i)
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
    draw();
  }
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0xAD");
  load_sounds();
  loop();
  close_sounds();
  CloseWindow();
  return 0;
}
