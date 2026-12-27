/**
 * @file game.c
 * @brief Sorting draws by material to reduce state changes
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
 * FROM, CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS
 * IN THE SOFTWARE.
 */

#include "game.h"
#include "material.h"
#include "raylib.h"

// Number of draws.
#define COUNT 200

// Four materials, ordered by shader then texture.
static const material_t MATS[] = {{0, 0, 0, true, MAROON},
                                  {0, 1, 0, true, ORANGE},
                                  {1, 0, 0, true, DARKGREEN},
                                  {1, 1, 0, true, DARKBLUE}};
// Draws as spawned.
static draw_t list[DRAW_MAX];
// Draws as shown, sorted or not.
static draw_t view[DRAW_MAX];
// Sorting on.
static bool sorted = true;

/**
 * @brief Fill the list with random draws
 *
 * @param none
 * @return none
 */
static void spawn(void) {
  for (int i = 0; i < COUNT; ++i)
    list[i] = (draw_t){MATS[GetRandomValue(0, 3)],
                       {(float)GetRandomValue(0, SCREEN_W - 20),
                        (float)GetRandomValue(60, SCREEN_H - 20)},
                       18.0f,
                       i};
}

/**
 * @brief Read the respawn and sort keys
 *
 * @param none
 * @return none
 */
static void read_keys(void) {
  if (IsKeyPressed(KEY_R))
    spawn();
  if (IsKeyPressed(KEY_S))
    sorted = !sorted;
}

/**
 * @brief Copy the list and optionally sort it
 *
 * @param none
 * @return none
 */
static void update(void) {
  read_keys();
  for (int i = 0; i < COUNT; ++i)
    view[i] = list[i];
  if (sorted)
    draws_sort(view, COUNT);
}

/**
 * @brief Draw every square in view order
 *
 * @param none
 * @return none
 */
static void draw_squares(void) {
  for (int i = 0; i < COUNT; ++i)
    DrawRectangleV(view[i].pos, (Vector2){view[i].size, view[i].size},
                   view[i].mat.tint);
}

/**
 * @brief Draw the batch counts and the hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("%s   batches %d (unsorted %d)",
                      sorted ? "sorted" : "raw", draws_batches(view, COUNT),
                      draws_batches(list, COUNT)),
           10, 10, 16, DARKGRAY);
  DrawText("S: sorting  R: respawn  Esc quit", 10, 30, 16, GRAY);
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
  draw_squares();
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

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x4A: Materials");
  spawn();
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
