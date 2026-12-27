/**
 * @file game.c
 * @brief Visualizing the math helpers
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
#include "mathx.h"
#include "raylib.h"
#include <math.h>

// Mover travel in pixels.
#define MOVE_X0 100.0f
#define MOVE_X1 700.0f
// Arrow pivot.
#define PIVOT_X 400.0f
#define PIVOT_Y 380.0f
// Ray origin and sphere.
#define ORIGIN_X 400.0f
#define ORIGIN_Y 225.0f
#define SPHERE_X 600.0f
#define SPHERE_Y 150.0f
#define SPHERE_R 60.0f
// Crossings per second: 0.5 is one crossing every 2 seconds.
#define PHASE_SPEED 0.5f
// Arrow smoothing per frame.
#define ARROW_STEP 0.1f

// Position in the cycle: 0..1 going right, 1..2 coming back.
static float t;
// Smoothed arrow angle.
static float arrow;

/**
 * @brief Angle from the pivot to the mouse
 *
 * @param none
 * @return angle in radians
 */
static float target_angle(void) {
  Vector2 m = GetMousePosition();
  return atan2f(m.y - PIVOT_Y, m.x - PIVOT_X);
}

/**
 * @brief Advance the cycle and the arrow
 *
 * @param none
 * @return none
 */
static void update(void) {
  float dt = GetFrameTime();
  t += dt * PHASE_SPEED;
  if (t > 2.0f)
    t -= 2.0f;
  arrow = mathx_lerp_angle(arrow, target_angle(), ARROW_STEP);
}

/**
 * @brief Unit direction from the ray origin to the mouse
 *
 * @param none
 * @return direction
 */
static Vector3 ray_dir(void) {
  Vector2 m = GetMousePosition();
  return mathx_normalize((Vector3){m.x - ORIGIN_X, m.y - ORIGIN_Y, 0.0f});
}

/**
 * @brief Draw the eased moving square
 *
 * @param none
 * @return none
 */
static void draw_mover(void) {
  float u = mathx_smoothstep(t <= 1.0f ? t : 2.0f - t);
  float x = mathx_lerp(MOVE_X0, MOVE_X1, u);
  DrawRectangle((int)x - 10, 215, 20, 20, MAROON);
}

/**
 * @brief Draw the arrow that chases the mouse
 *
 * @param none
 * @return none
 */
static void draw_arrow(void) {
  Vector2 p = {PIVOT_X + cosf(arrow) * 40.0f, PIVOT_Y + sinf(arrow) * 40.0f};
  DrawCircle((int)PIVOT_X, (int)PIVOT_Y, 4.0f, DARKGRAY);
  DrawLine((int)PIVOT_X, (int)PIVOT_Y, (int)p.x, (int)p.y, DARKGRAY);
}

/**
 * @brief Draw the ray-sphere hit point
 *
 * @param o origin
 * @param d direction
 * @param t hit distance
 * @return none
 */
static void draw_hit(Vector3 o, Vector3 d, float t) {
  DrawCircle((int)(o.x + d.x * t), (int)(o.y + d.y * t), 6.0f, RED);
}

/**
 * @brief Whether the ray from the origin hits the sphere
 *
 * @param o origin
 * @param d direction
 * @param t receives the hit distance
 * @return true on a hit
 */
static bool sphere_hit(Vector3 o, Vector3 d, float *t) {
  return mathx_ray_sphere(o, d, (Vector3){SPHERE_X, SPHERE_Y, 0}, SPHERE_R, t);
}

/**
 * @brief Draw the sphere and the hit point when there is one
 *
 * @param o ray origin
 * @param d ray direction
 * @return none
 */
static void draw_sphere(Vector3 o, Vector3 d) {
  float t_hit;
  bool hit = sphere_hit(o, d, &t_hit);
  DrawCircleLines((int)SPHERE_X, (int)SPHERE_Y, SPHERE_R,
                  hit ? RED : LIGHTGRAY);
  if (hit)
    draw_hit(o, d, t_hit);
}

/**
 * @brief Draw the ray and the sphere it is tested against
 *
 * @param none
 * @return none
 */
static void draw_ray(void) {
  Vector3 o = {ORIGIN_X, ORIGIN_Y, 0}, d = ray_dir();
  draw_sphere(o, d);
}

/**
 * @brief Draw the mover and the arrow
 *
 * @param none
 * @return none
 */
static void draw_demos(void) {
  draw_mover();
  draw_arrow();
}

/**
 * @brief Draw the live values and the hint
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("t %.2f  arrow %.2f", t, arrow), 10, 10, 16, DARKGRAY);
  DrawText("move the mouse to aim", 10, 30, 16, GRAY);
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
  draw_demos();
  draw_ray();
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x24: Math");
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
