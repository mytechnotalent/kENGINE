/**
 * @file game.c
 * @brief A shot ray picking the nearest box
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
#include "hitscan.h"
#include "raylib.h"
#include "raymath.h"

// Boxes in the demo.
#define N 5
// Maximum shot distance.
#define MAX_T 900.0f

// The boxes and the eye.
static hs_box_t boxes[N];
static Vector3 eye = {100, 50, 0};

/**
 * @brief Build the demo boxes
 *
 * @param none
 * @return none
 */
static void build(void) {
  boxes[0] = (hs_box_t){{520, 60, -1}, {620, 200, 1}, 0};
  boxes[1] = (hs_box_t){{200, 260, -1}, {420, 360, 1}, 1};
  boxes[2] = (hs_box_t){{600, 280, -1}, {700, 420, 1}, 2};
  boxes[3] = (hs_box_t){{80, 120, -1}, {160, 220, 1}, 3};
  boxes[4] = (hs_box_t){{300, 80, -1}, {380, 160, 1}, 4};
}

/**
 * @brief The ray from the eye toward the mouse
 *
 * @param none
 * @return unit direction
 */
static Vector3 aim(void) {
  Vector2 m = GetMousePosition();
  Vector2 d = Vector2Subtract(m, (Vector2){eye.x, eye.y});
  Vector2 u = Vector2Normalize(d);
  return (Vector3){u.x, u.y, 0};
}

/**
 * @brief Draw the boxes, highlighting the hit one
 *
 * @param h hit
 * @return none
 */
static void draw_boxes(const hs_hit_t *h) {
  for (int i = 0; i < N; ++i)
    DrawRectangleLines((int)boxes[i].min.x, (int)boxes[i].min.y,
                       (int)(boxes[i].max.x - boxes[i].min.x),
                       (int)(boxes[i].max.y - boxes[i].min.y),
                       h->hit && h->id == i ? GOLD : LIGHTGRAY);
}

/**
 * @brief Draw the shot ray and its hit marker
 *
 * @param h hit
 * @return none
 */
static void draw_shot(const hs_hit_t *h) {
  Vector3 dir = aim();
  Vector3 end = h->hit ? h->p : Vector3Add(eye, Vector3Scale(dir, MAX_T));
  DrawLineV((Vector2){eye.x, eye.y}, (Vector2){end.x, end.y}, MAROON);
  if (h->hit)
    DrawCircleV((Vector2){h->p.x, h->p.y}, 6.0f, MAROON);
}

/**
 * @brief Draw the hit readout and the hints
 *
 * @param h hit
 * @return none
 */
static void draw_hud(const hs_hit_t *h) {
  DrawText(
      TextFormat("hit %d  t %.0f", h->hit ? h->id : -1, h->hit ? h->t : 0.0f),
      10, 10, 16, DARKGRAY);
  DrawText("move the mouse   Esc quit", 10, 30, 16, GRAY);
}

/**
 * @brief Draw the boxes, the ray and the HUD
 *
 * @param h hit
 * @return none
 */
static void draw_parts(const hs_hit_t *h) {
  draw_boxes(h);
  draw_shot(h);
  draw_hud(h);
}

/**
 * @brief Draw one frame
 *
 * @param none
 * @return none
 */
static void draw(void) {
  hs_hit_t h = hs_cast(boxes, N, eye, aim(), MAX_T);
  BeginDrawing();
  ClearBackground(RAYWHITE);
  draw_parts(&h);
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x88: Hitscan");
  build();
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
