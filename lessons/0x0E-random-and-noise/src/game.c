/**
 * @file game.c
 * @brief Random stars and smooth terrain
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
#include "noise.h"
#include "rng.h"
#include "raylib.h"

// Number of stars.
#define STARS 120
// Horizontal step of the terrain line in pixels.
#define STEP 4
// Terrain base height and amplitude in pixels.
#define BASE 300.0f
#define AMP 80.0f
// Terrain frequency per pixel.
#define FREQ 0.01f
// Scroll speed in pixels per second.
#define SCROLL 90.0f

// Random generator for the stars.
static rng_t rng;
// Star positions.
static Vector2 stars[STARS];
// Current noise seed.
static uint32_t seed = 1;
// Horizontal terrain scroll.
static float scroll;

/**
 * @brief Reseed the generator and place the stars
 *
 * @param none
 * @return none
 */
static void reset(void) {
  rng_seed(&rng, seed);
  for (int i = 0; i < STARS; ++i)
    stars[i] = (Vector2){(float)rng_range(&rng, 0, SCREEN_W),
                         (float)rng_range(&rng, 0, SCREEN_H)};
  scroll = 0.0f;
}

/**
 * @brief Scroll the terrain and reseed on R
 *
 * @param none
 * @return none
 */
static void update(void) {
  scroll += SCROLL * GetFrameTime();
  if (IsKeyPressed(KEY_R))
    ++seed, reset();
}

/**
 * @brief Terrain height at a screen column
 *
 * @param x screen column
 * @return y in pixels
 */
static float terrain_y(float x) {
  return BASE + AMP * noise_value((x + scroll) * FREQ, seed);
}

/**
 * @brief Draw the star field
 *
 * @param none
 * @return none
 */
static void draw_stars(void) {
  for (int i = 0; i < STARS; ++i)
    DrawCircleV(stars[i], 1.5f, LIGHTGRAY);
}

/**
 * @brief Draw the terrain line
 *
 * @param none
 * @return none
 */
static void draw_terrain(void) {
  for (int x = 0; x < SCREEN_W; x += STEP) {
    float y0 = terrain_y((float)x);
    float y1 = terrain_y((float)(x + STEP));
    DrawLine(x, (int)y0, x + STEP, (int)y1, MAROON);
  }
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
  draw_stars();
  draw_terrain();
  DrawText(TextFormat("seed: %u   R: reseed", seed), 10, 10, 16, DARKGRAY);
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x0E: Random");
  SetTargetFPS(60);
  reset();
  loop();
  CloseWindow();
  return 0;
}
