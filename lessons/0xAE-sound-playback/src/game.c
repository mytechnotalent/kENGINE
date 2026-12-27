/**
 * @file game.c
 * @brief The Lesson 0xAE demo window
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
#include "player.h"
#include "raylib.h"
#include "soundfx.h"

// Title shown at the top of the window.
#define TITLE "Sound Playback"
// Key help shown at the bottom.
#define KEYS "1 shot  2 hit  3 pickup  4 door  5 ghost  Esc quit"

// Manifest, load state, sound data and player.
static sfx_manifest_t fx;
static sfx_loader_t ld;
static sfx_bank_t bank;
static sfx_player_t pl;
// Result of the last request.
static const char *last = "press a number";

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
 * @brief Open the audio device and load every sound
 *
 * @param none
 * @return none
 */
static void load_sounds(void) {
  InitAudioDevice();
  build_manifest();
  bank_decode(&bank, &fx, &ld);
  bank_upload(&bank, &ld);
  player_init(&pl, &fx);
}

/**
 * @brief Ask for a sound by name and play it when the gate agrees
 *
 * @param name slot name
 * @return none
 */
static void request(const char *name) {
  bool ok = player_play(&pl, &fx, &ld, name);
  last = ok ? "accepted" : "refused: not loaded";
  if (ok)
    bank_play(&bank, sfx_find(&fx, name));
}

/**
 * @brief Read the number keys
 *
 * @param none
 * @return none
 */
static void update(void) {
  for (int i = 0; i < fx.count; ++i)
    if (IsKeyPressed(KEY_ONE + i))
      request(fx.slots[i].name);
}

/**
 * @brief Draw one slot row
 *
 * @param i slot index
 * @return none
 */
static void draw_row(int i) {
  int y = 100 + i * 34;
  DrawText(TextFormat("%d  %s", i + 1, fx.slots[i].name), 40, y, 20, DARKGRAY);
  DrawText(TextFormat("plays: %d", player_plays(&pl, i)), 260, y, 20, MAROON);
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
 * @brief Draw every slot, the total and the last answer
 *
 * @param none
 * @return none
 */
static void draw_body(void) {
  for (int i = 0; i < fx.count; ++i)
    draw_row(i);
  DrawText(TextFormat("total: %d", player_total(&pl)), 40, 300, 20, DARKGRAY);
  DrawText(last, 40, 340, 20, DARKBLUE);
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0xAE");
  load_sounds();
  loop();
  close_sounds();
  CloseWindow();
  return 0;
}
