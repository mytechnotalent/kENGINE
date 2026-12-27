/**
 * @file game.c
 * @brief Using assets fetched from a pack by name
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
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER
 * DEALINGS IN THE SOFTWARE.
 */

#include "game.h"
#include "pack.h"
#include "raylib.h"

// Palette size.
#define SWATCHES 8
// Tile grid size.
#define TILE_COLS 8
#define TILE_ROWS 3

// The pack.
static pack_t pack;
// Palette stored in the pack.
static const Color PALETTE[SWATCHES] = {
    MAROON, ORANGE, GOLD, DARKGREEN, SKYBLUE, DARKBLUE, DARKPURPLE, GRAY};
// Tile ids stored in the pack.
static int TILES[TILE_COLS * TILE_ROWS];

/**
 * @brief Pack the generated assets
 *
 * @param none
 * @return none
 */
static void build(void) {
  pack_init(&pack);
  pack_add(&pack, "palette", PALETTE, (int)sizeof PALETTE);
  for (int i = 0; i < TILE_COLS * TILE_ROWS; ++i)
    TILES[i] = i % SWATCHES;
  pack_add(&pack, "tiles", TILES, (int)sizeof TILES);
  pack_add(&pack, "hello", "kENGINE pack", 13);
}

/**
 * @brief Draw the palette read back from the pack
 *
 * @param none
 * @return none
 */
static void draw_swatches(void) {
  int n;
  const Color *pal = pack_get(&pack, "palette", &n);
  for (int i = 0; i < n / (int)sizeof(Color); ++i)
    DrawRectangle(20 + i * 40, 80, 32, 32, pal[i]);
}

/**
 * @brief Draw the tile grid with tiles and colors from the pack
 *
 * @param none
 * @return none
 */
static void draw_grid(void) {
  int n, colors;
  const int *tiles = pack_get(&pack, "tiles", &n);
  const Color *pal = pack_get(&pack, "palette", &colors);
  for (int i = 0; i < n / (int)sizeof(int); ++i)
    DrawRectangle(20 + (i % TILE_COLS) * 40, 140 + (i / TILE_COLS) * 40, 36, 36,
                  pal[tiles[i]]);
}

/**
 * @brief Draw the packed string
 *
 * @param none
 * @return none
 */
static void draw_greeting(void) {
  int n;
  const char *s = pack_get(&pack, "hello", &n);
  DrawText(TextFormat("%.*s (%d bytes)", n, s, n), 20, 290, 20, DARKGRAY);
}

/**
 * @brief Draw every asset
 *
 * @param none
 * @return none
 */
static void draw_assets(void) {
  draw_swatches();
  draw_grid();
  draw_greeting();
}

/**
 * @brief List the pack directory
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  for (int i = 0; i < pack.count; ++i)
    DrawText(TextFormat("%s  %d bytes at %d", pack.entries[i].name,
                        pack.entries[i].size, pack.entries[i].offset),
             380, 80 + i * 20, 16, GRAY);
  DrawText(TextFormat("%d bytes packed", pack_used(&pack)), 380, 160, 16,
           DARKGRAY);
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
  draw_assets();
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
    draw();
  }
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x66: Packing");
  build();
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
