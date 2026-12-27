/**
 * @file game.c
 * @brief A point leaving a fading ribbon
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
#include "trail.h"
#include "raylib.h"
#include <math.h>

// Orbit radius and speed for the automatic point.
#define ORBIT 140.0f
#define SPEED 1.4f
// Center of the orbit.
#define CX 400.0f
#define CY 250.0f
// Minimum distance between stored points.
#define MIN_DIST 8.0f
// Ribbon width in pixels.
#define WIDTH 10.0f

// The trail.
static trail_t trail;
// Seconds since start.
static float t;
// Follow the mouse instead of the orbit.
static bool mouse_mode;

/**
 * @brief Position of the moving point
 *
 * @param none
 * @return position
 */
static Vector2 head_pos(void) {
  if (mouse_mode)
    return GetMousePosition();
  return (Vector2){CX + cosf(t * SPEED) * ORBIT, CY + sinf(t * SPEED) * ORBIT};
}

/**
 * @brief Advance time, store the point and read keys
 *
 * @param none
 * @return none
 */
static void update(void) {
  t += GetFrameTime();
  trail_push_if(&trail, head_pos(), MIN_DIST);
  if (IsKeyPressed(KEY_C))
    trail_init(&trail);
  if (IsKeyPressed(KEY_M))
    mouse_mode = !mouse_mode;
}

/**
 * @brief Draw the ribbon segments and the head
 *
 * @param none
 * @return none
 */
static void draw_trail(void) {
  seg_t segs[TRAIL_MAX];
  int n = trail_segments(&trail, segs, TRAIL_MAX);
  for (int i = 0; i < n; ++i)
    DrawLineEx(segs[i].p0, segs[i].p1, WIDTH * segs[i].alpha,
               Fade(MAROON, segs[i].alpha));
  DrawCircleV(head_pos(), 6.0f, DARKBLUE);
}

/**
 * @brief Draw the counters and the hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("points %d  %s", trail_count(&trail),
                      mouse_mode ? "mouse" : "orbit"),
           10, 10, 16, DARKGRAY);
  DrawText("M: mode  C: clear  Esc quit", 10, 30, 16, GRAY);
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
  draw_trail();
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x7E: Trails");
  trail_init(&trail);
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
