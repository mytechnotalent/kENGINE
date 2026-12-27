/**
 * @file game.c
 * @brief Rendering into a resizable target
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
#include "dyn.h"
#include "raylib.h"
#include <math.h>

// Frame budget in milliseconds (60 FPS).
#define BUDGET 16.7f
// Milliseconds the simulated load costs at full scale.
#define HEAVY_MS 24.0
// Rotation speed in radians per second.
#define SPIN 1.0f

// Render target, resized with the scale.
static RenderTexture2D target;
// Current target size.
static int tw, th;
// Dynamic resolution state.
static dyn_t dyn;
// Heavy load on.
static bool heavy;
// Time the current frame started, in seconds.
static double started;
// Rotation angle.
static float angle;
// Work of the last frame and its smoothed value, in milliseconds.
static float work, ms;

/**
 * @brief Recreate the target at a size
 *
 * @param w width
 * @param h height
 * @return none
 */
static void make_target(int w, int h) {
  UnloadRenderTexture(target);
  target = LoadRenderTexture(w, h);
  SetTextureFilter(target.texture, TEXTURE_FILTER_POINT);
  tw = w, th = h;
}

/**
 * @brief Recreate the target when its size changes
 *
 * @param none
 * @return none
 */
static void resize_target(void) {
  int w = dyn_size(SCREEN_W, dyn.scale), h = dyn_size(SCREEN_H, dyn.scale);
  if (w != tw || h != th)
    make_target(w, h);
}

/**
 * @brief Busy-wait as long as a slow renderer would need for this many pixels
 *
 * @param none
 * @return none
 */
static void heavy_work(void) {
  double seconds = HEAVY_MS * dyn.scale * dyn.scale / 1000.0;
  double end = GetTime() + (heavy ? seconds : 0.0);
  while (GetTime() < end)
    ;
}

/**
 * @brief Draw a ring of orbiting circles
 *
 * @param none
 * @return none
 */
static void draw_circles(void) {
  for (int i = 0; i < 12; ++i)
    DrawCircle((int)(tw / 2.0f + cosf(angle + (float)i) * tw * 0.3f),
               (int)(th / 2.0f + sinf(angle + (float)i) * th * 0.3f),
               tw * 0.06f, (Color){(unsigned char)(20 * i), 80, 180, 255});
}

/**
 * @brief Draw the animated scene into the target
 *
 * @param none
 * @return none
 */
static void draw_scene(void) {
  BeginTextureMode(target);
  ClearBackground(RAYWHITE);
  draw_circles();
  EndTextureMode();
}

/**
 * @brief Draw the target stretched to the window
 *
 * @param none
 * @return none
 */
static void present(void) {
  Rectangle src = {0, 0, (float)tw, -(float)th};
  Rectangle dst = {0, 0, (float)GetScreenWidth(), (float)GetScreenHeight()};
  DrawTexturePro(target.texture, src, dst, (Vector2){0}, 0.0f, WHITE);
}

/**
 * @brief Read the load and reset keys
 *
 * @param none
 * @return none
 */
static void update_keys(void) {
  if (IsKeyPressed(KEY_H))
    heavy = !heavy;
  if (IsKeyPressed(KEY_R))
    dyn.scale = dyn.max, resize_target();
}

/**
 * @brief Start the clock, advance the animation and smooth the work time
 *
 * @param none
 * @return none
 */
static void measure(void) {
  started = GetTime();
  angle += SPIN * GetFrameTime();
  ms += (work - ms) * 0.3f;
}

/**
 * @brief Measure, simulate and adjust the scale
 *
 * @param none
 * @return none
 */
static void update(void) {
  measure();
  heavy_work();
  dyn_update(&dyn, ms);
  resize_target();
  update_keys();
}

/**
 * @brief Draw the scale, the times and the size
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("scale %.0f%%   work %.1f / %.1f ms   %dx%d",
                      dyn.scale * 100.0f, ms, dyn.target_ms, tw, th),
           10, 10, 16, DARKGRAY);
  DrawText("H: heavy load   R: reset scale   Esc quit", 10, 30, 16, GRAY);
}

/**
 * @brief Draw one frame and time the work before the frame cap waits
 *
 * @param none
 * @return none
 */
static void draw(void) {
  draw_scene();
  BeginDrawing();
  present();
  draw_hud();
  work = (float)(GetTime() - started) * 1000.0f;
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
 * @brief Set up the scale, target and frame cap
 *
 * @param none
 * @return none
 */
static void game_init(void) {
  dyn_init(&dyn, BUDGET, DYN_MIN, DYN_MAX);
  resize_target();
  SetTargetFPS(60);
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x52: Render Scale");
  game_init();
  loop();
  UnloadRenderTexture(target);
  CloseWindow();
  return 0;
}
