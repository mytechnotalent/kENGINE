/**
 * @file game.c
 * @brief The Lesson 0xA9 demo window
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

// Title shown at the top of the window.
#define TITLE "Sheet Packing"
// Key help shown at the bottom.
#define KEYS "Space add the next rectangle  R start again  Esc quit"

// Atlas size in pixels.
#define ATLAS_W 200
#define ATLAS_H 100
// Size on screen compared with the atlas.
#define ZOOM 3

// Sizes to pack, in order; the fifth is wider than the atlas.
static const int sizes[][2] = {{60, 30}, {70, 20},  {50, 40},
                               {40, 25}, {220, 10}, {90, 30},
                               {64, 25}, {60, 25},  {100, 40}};
// Number of sizes.
#define SIZES ((int)(sizeof(sizes) / sizeof(sizes[0])))

// The packer, the next size to try and how many did not fit.
static packer_t p;
static int next;
static int refused;

/**
 * @brief Empty the atlas
 *
 * @param none
 * @return none
 */
static void restart(void) {
  packer_init(&p, ATLAS_W, ATLAS_H);
  next = 0;
  refused = 0;
}

/**
 * @brief Read the keys
 *
 * @param none
 * @return none
 */
static void update(void) {
  if (IsKeyPressed(KEY_R))
    restart();
  if (!IsKeyPressed(KEY_SPACE) || next >= SIZES)
    return;
  refused += packer_add(&p, sizes[next][0], sizes[next][1]) ? 0 : 1;
  next++;
}

/**
 * @brief Draw one packed rectangle
 *
 * @param i index
 * @return none
 */
static void draw_rect(int i) {
  pack_rect_t r = packer_rect(&p, i);
  int x = 40 + r.x * ZOOM, y = 80 + r.y * ZOOM;
  DrawRectangle(x, y, r.w * ZOOM, r.h * ZOOM, Fade(SKYBLUE, 0.5f));
  DrawRectangleLines(x, y, r.w * ZOOM, r.h * ZOOM, DARKBLUE);
  DrawText(TextFormat("%d: %dx%d", i, r.w, r.h), x + 4, y + 4, 16, DARKGRAY);
}

/**
 * @brief Draw the counts and the next size
 *
 * @param none
 * @return none
 */
static void draw_status(void) {
  int done = packer_count(&p);
  DrawText(TextFormat("packed %d  refused %d", done, refused), 40, 388, 20,
           MAROON);
  if (next < SIZES)
    DrawText(TextFormat("next %dx%d", sizes[next][0], sizes[next][1]), 400, 388,
             20, DARKGRAY);
}

/**
 * @brief Draw the atlas and its rectangles
 *
 * @param none
 * @return none
 */
static void draw_body(void) {
  DrawRectangleLines(40, 80, ATLAS_W * ZOOM, ATLAS_H * ZOOM, GRAY);
  for (int i = 0; i < packer_count(&p); ++i)
    draw_rect(i);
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
    update();
    draw();
  }
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0xA9");
  restart();
  loop();
  CloseWindow();
  return 0;
}
