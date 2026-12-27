/**
 * @file game.c
 * @brief Drawing a tile grid from a sliced tileset with flip flags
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
#include "tileset.h"
#include "raylib.h"

// Tile size in pixels.
#define TILE 32
// Grid size.
#define COLS 16
#define ROWS 10

// The tileset description.
static const tileset_t TS = {4, TILE, TILE, 0, 0};
// The tileset texture.
static Texture2D tex;
// The tile grid.
static unsigned GRID[ROWS][COLS];

/**
 * @brief Paint one tile of the atlas
 *
 * @param img image
 * @param tx tile column
 * @param ty tile row
 * @return none
 */
static void tile_pixels(Image *img, int tx, int ty) {
  for (int y = 0; y < TILE; ++y)
    for (int x = 0; x < TILE; ++x)
      ImageDrawPixel(img, tx * TILE + x, ty * TILE + y,
                     (Color){(unsigned char)(40 * tx), (unsigned char)(40 * ty),
                             (unsigned char)(90 + 20 * (x / 8 + y / 8)), 255});
}

/**
 * @brief Fill the atlas image
 *
 * @param img image
 * @return none
 */
static void fill_tiles(Image *img) {
  for (int ty = 0; ty < 4; ++ty)
    for (int tx = 0; tx < 4; ++tx)
      tile_pixels(img, tx, ty);
}

/**
 * @brief Build the tileset texture
 *
 * @param none
 * @return texture
 */
static Texture2D make_tileset(void) {
  Image img = GenImageColor(128, 128, BLANK);
  fill_tiles(&img);
  Texture2D t = LoadTextureFromImage(img);
  UnloadImage(img);
  return t;
}

/**
 * @brief GID for one grid cell, with some flip flags
 *
 * @param x column
 * @param y row
 * @return gid
 */
static unsigned cell_gid(int x, int y) {
  unsigned id = (unsigned)((x / 2 + y / 2) % 16 + 1);
  unsigned flip = (x + y) % 3 == 0 ? TILE_FLIP_H : 0u;
  flip |= (x * y) % 5 == 0 ? TILE_FLIP_V : 0u;
  return id | flip;
}

/**
 * @brief Fill the grid
 *
 * @param none
 * @return none
 */
static void fill_grid(void) {
  for (int y = 0; y < ROWS; ++y)
    for (int x = 0; x < COLS; ++x)
      GRID[y][x] = cell_gid(x, y);
}

/**
 * @brief Draw one tile when the atlas has it
 *
 * @param x column
 * @param y row
 * @return none
 */
static void draw_cell(int x, int y) {
  Rectangle src = tile_rect_gid(&TS, GRID[y][x]);
  if (src.width == 0.0f)
    return;
  Rectangle dst = {(float)x * TILE, (float)y * TILE, TILE, TILE};
  DrawTexturePro(tex, src, dst, (Vector2){0}, 0.0f, WHITE);
}

/**
 * @brief Draw the tile grid
 *
 * @param none
 * @return none
 */
static void draw_map(void) {
  for (int y = 0; y < ROWS; ++y)
    for (int x = 0; x < COLS; ++x)
      draw_cell(x, y);
}

/**
 * @brief Draw the tileset atlas small in the corner
 *
 * @param none
 * @return none
 */
static void draw_atlas(void) {
  DrawTextureEx(tex, (Vector2){560, 340}, 0.0f, 0.6f, GRAY);
  DrawText("tileset", 560, 420, 16, GRAY);
}

/**
 * @brief Draw the description
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText("GIDs with flip flags drawn from a sliced tileset", 10, 10, 16,
           DARKGRAY);
  DrawText("H flipped, V flipped, plain", 10, 30, 16, GRAY);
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
  draw_map();
  draw_atlas();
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

/**
 * @brief Fill the grid and load the atlas
 *
 * @param none
 * @return none
 */
static void game_init(void) {
  fill_grid();
  tex = make_tileset();
  SetTargetFPS(60);
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x60: Tiled");
  game_init();
  loop();
  UnloadTexture(tex);
  CloseWindow();
  return 0;
}
