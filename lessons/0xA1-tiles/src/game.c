/**
 * @file game.c
 * @brief Lesson 0xA1: draw tiles from a real tileset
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
#include "raylib.h"
#include "tileset.h"

// Number of tiles in the image.
#define TILES 8
// Keys of the demo.
#define HELP "Left/Right tile   H flip across   V flip down   Esc quit"

// assets/tiles.png: 4 columns of 128x128 tiles, margin 2, spacing 1.
static const tileset_t TS = {4, 128, 128, 2, 1};
// The tileset image.
static Texture2D tex;
// The chosen tile, with its flip bits.
static unsigned gid = 8;

/**
 * @brief Go to another tile and keep the flips
 *
 * @param step 1 or -1
 * @return none
 */
static void change_tile(int step) {
  int id = (tile_id(gid) - 1 + step + TILES) % TILES + 1;
  gid = (gid & ~TILE_MASK) | (unsigned)id;
}

/**
 * @brief Read the two flip keys: each press turns one bit on or off
 *
 * @param none
 * @return none
 */
static void read_flips(void) {
  if (IsKeyPressed(KEY_H))
    gid ^= TILE_FLIP_H;
  if (IsKeyPressed(KEY_V))
    gid ^= TILE_FLIP_V;
}

/**
 * @brief Read every key
 *
 * @param none
 * @return none
 */
static void update(void) {
  if (IsKeyPressed(KEY_RIGHT))
    change_tile(1);
  if (IsKeyPressed(KEY_LEFT))
    change_tile(-1);
  read_flips();
}

/**
 * @brief Draw the whole image and a frame around the chosen tile
 *
 * @param none
 * @return none
 */
static void draw_sheet(void) {
  Rectangle r = tile_rect(&TS, tile_id(gid));
  DrawTexture(tex, 20, 90, WHITE);
  r.x += 20, r.y += 90;
  DrawRectangleLinesEx(r, 4.0f, YELLOW);
}

/**
 * @brief Draw the chosen tile alone, flipped as asked
 *
 * @param none
 * @return none
 */
static void draw_tile(void) {
  Rectangle to = {590, 90, 160, 160};
  DrawTexturePro(tex, tile_rect_gid(&TS, gid), to, (Vector2){0, 0}, 0.0f,
                 WHITE);
  DrawText(TextFormat("tile %d", tile_id(gid)), 590, 265, 20, DARKGRAY);
  DrawText(TextFormat("gid 0x%08X", gid), 590, 290, 20, DARKGRAY);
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
  DrawText("Tiles", 20, 30, 36, MAROON);
  draw_sheet(), draw_tile();
  DrawText(HELP, 20, 400, 16, GRAY);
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

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0xA1: Tiles");
  tex = LoadTexture("assets/tiles.png");
  SetTargetFPS(60);
  loop();
  UnloadTexture(tex), CloseWindow();
  return 0;
}
