/**
 * @file game.c
 * @brief The Lesson 0xAF demo window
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

#include "audio_meta.h"
#include "game.h"
#include "raylib.h"

// Title shown at the top of the window.
#define TITLE "Sound Milestone"
// Key help shown at the bottom.
#define KEYS "1 shot  2 hit  3 pickup  4 door  Esc quit"

// Map file, relative to the lesson folder.
#define MAP_PATH "assets/maps/dungeon.json"

// The milestone state.
static audio_meta_t am;

/**
 * @brief Open the audio device and load the map metadata and the sounds
 *
 * @param none
 * @return none
 */
static void setup(void) {
  InitAudioDevice();
  audio_meta_init(&am);
  audio_meta_load_all(&am, MAP_PATH);
  bank_upload(&am.bank, &am.loader);
}

/**
 * @brief Read the number keys
 *
 * @param none
 * @return none
 */
static void update(void) {
  for (int i = 0; i < am.sfx.count; ++i)
    if (IsKeyPressed(KEY_ONE + i))
      audio_meta_play(&am, am.sfx.slots[i].name);
}

/**
 * @brief Draw one sound row
 *
 * @param i slot index
 * @return none
 */
static void draw_row(int i) {
  int y = 180 + i * 30;
  DrawText(TextFormat("%d  %s", i + 1, am.sfx.slots[i].name), 40, y, 20,
           DARKGRAY);
  DrawText(TextFormat("%.2f s  plays: %d", bank_seconds(&am.bank, i),
                      player_plays(&am.player, i)),
           260, y, 20, MAROON);
}

/**
 * @brief Release the sounds and the audio device
 *
 * @param none
 * @return none
 */
static void close_all(void) {
  audio_meta_unload(&am);
  CloseAudioDevice();
}

/**
 * @brief Draw the metadata
 *
 * @param none
 * @return none
 */
static void draw_meta(void) {
  const map_meta_t *m = &am.meta;
  DrawText(TextFormat("%s by %s", m->name, m->author), 40, 90, 20, DARKGRAY);
  DrawText(TextFormat("version %d  par %d s", m->version, m->par_time), 40, 120,
           20, DARKGRAY);
}

/**
 * @brief Draw the metadata, the sounds and the verdict
 *
 * @param none
 * @return none
 */
static void draw_body(void) {
  bool ok = audio_meta_ready(&am);
  draw_meta();
  for (int i = 0; i < am.sfx.count; ++i)
    draw_row(i);
  DrawText(ok ? "ready" : "not ready", 40, 330, 20, ok ? DARKGREEN : MAROON);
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0xAF");
  setup();
  loop();
  close_all();
  CloseWindow();
  return 0;
}
