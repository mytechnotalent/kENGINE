/**
 * @file game.c
 * @brief Actors sharing one reference-counted texture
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
#include "assets.h"
#include "raylib.h"
#include <stddef.h>

// Actor texture size in pixels.
#define SPRITE 32
// Actor spacing on screen.
#define GAP 50
// Maximum actors.
#define ACTORS_MAX 16

// The one generated texture.
static Texture2D sprite;
// Number of actors holding a reference.
static int actors;

/**
 * @brief Load the shared texture
 *
 * @param name asset name, unused
 * @return the texture
 */
static void *load_texture(const char *name) {
  (void)name;
  Image img = GenImageColor(SPRITE, SPRITE, MAROON);
  sprite = LoadTextureFromImage(img);
  UnloadImage(img);
  return &sprite;
}

/**
 * @brief Release the shared texture
 *
 * @param data asset data, unused
 * @return none
 */
static void unload_texture(void *data) {
  (void)data;
  UnloadTexture(sprite);
}

/**
 * @brief Add one actor holding a reference
 *
 * @param a cache
 * @return none
 */
static void actors_add(assets_t *a) {
  if (actors < ACTORS_MAX && assets_acquire(a, "sprite") != NULL)
    ++actors;
}

/**
 * @brief Remove one actor, releasing its reference
 *
 * @param a cache
 * @return none
 */
static void actors_remove(assets_t *a) {
  if (actors > 0 && assets_release(a, "sprite"))
    --actors;
}

/**
 * @brief Read the add and remove keys
 *
 * @param a cache
 * @return none
 */
static void update(assets_t *a) {
  if (IsKeyPressed(KEY_SPACE))
    actors_add(a);
  if (IsKeyPressed(KEY_BACKSPACE))
    actors_remove(a);
}

/**
 * @brief Draw one sprite per actor
 *
 * @param none
 * @return none
 */
static void draw_actors(void) {
  for (int i = 0; i < actors; ++i)
    DrawTexture(sprite, 40 + (i % 10) * GAP, 100 + (i / 10) * GAP, WHITE);
}

/**
 * @brief Draw the statistics and the key hints
 *
 * @param a cache
 * @return none
 */
static void draw_hud(const assets_t *a) {
  DrawText(TextFormat("actors: %d   assets: %d   refs: %d", actors,
                      assets_count(a), assets_refs(a, "sprite")),
           10, 10, 16, DARKGRAY);
  DrawText("Space: add   Backspace: remove   Esc: quit", 10, 30, 16, GRAY);
}

/**
 * @brief Draw one frame
 *
 * @param a cache
 * @return none
 */
static void draw(const assets_t *a) {
  BeginDrawing();
  ClearBackground(RAYWHITE);
  draw_actors();
  draw_hud(a);
  EndDrawing();
}

/**
 * @brief Run the game loop until the window closes
 *
 * @param a cache
 * @return none
 */
static void loop(assets_t *a) {
  while (!WindowShouldClose()) {
    update(a);
    draw(a);
  }
}

/**
 * @brief Set up the cache with one actor
 *
 * @param a cache
 * @return none
 */
static void game_init(assets_t *a) {
  assets_init(a, load_texture, unload_texture);
  actors_add(a);
  SetTargetFPS(60);
}

/**
 * @brief Release every actor and the window
 *
 * @param a cache
 * @return none
 */
static void game_close(assets_t *a) {
  while (actors > 0)
    actors_remove(a);
  CloseWindow();
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x21: Assets");
  assets_t assets;
  game_init(&assets);
  loop(&assets);
  game_close(&assets);
  return 0;
}
