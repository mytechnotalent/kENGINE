/**
 * @file game.c
 * @brief Counting typed characters in a hash map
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
#include "hmap.h"
#include "raylib.h"

// Entries per row in the display.
#define COLS 8

// Character counts.
static hmap_t counts;

/**
 * @brief Count one typed character
 *
 * @param c printable character
 * @return none
 */
static void key_count(char c) {
  char key[2] = {c, '\0'};
  hmap_set(&counts, key, hmap_get(&counts, key) + 1);
}

/**
 * @brief Read typing and the clear key
 *
 * @param none
 * @return none
 */
static void update(void) {
  int c;
  while ((c = GetCharPressed()) > 0)
    if (c > 32 && c < 127)
      key_count((char)c);
  if (IsKeyPressed(KEY_DELETE) || IsKeyPressed(KEY_BACKSPACE))
    hmap_clear(&counts);
}

/**
 * @brief Draw one map entry
 *
 * @param i slot index
 * @param shown position in the display order
 * @return none
 */
static void draw_entry(int i, int shown) {
  int x = 20 + (shown % COLS) * 90;
  int y = 100 + (shown / COLS) * 24;
  DrawText(TextFormat("%s: %d", counts.entries[i].key, counts.entries[i].value),
           x, y, 20, DARKGRAY);
}

/**
 * @brief Draw every live entry
 *
 * @param none
 * @return none
 */
static void draw_counts(void) {
  int shown = 0;
  for (int i = 0; i < counts.capacity; ++i)
    if (counts.entries[i].key[0] != '\0')
      draw_entry(i, shown++);
}

/**
 * @brief Draw the map statistics and the key hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("keys: %d   capacity: %d", counts.count, counts.capacity),
           10, 10, 16, DARKGRAY);
  DrawText("type letters to count   Backspace: clear   Esc: quit", 10, 30, 16,
           GRAY);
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
  draw_counts();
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

/**
 * @brief Set up the map and the frame cap
 *
 * @param none
 * @return none
 */
static void game_init(void) {
  hmap_init(&counts);
  SetTargetFPS(60);
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x11: Hash Maps");
  game_init();
  loop();
  hmap_free(&counts);
  CloseWindow();
  return 0;
}
