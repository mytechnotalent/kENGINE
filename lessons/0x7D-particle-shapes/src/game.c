/**
 * @file game.c
 * @brief The same particles drawn as dots, streaks or rings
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
#include "pshape.h"
#include "raylib.h"
#include "raymath.h"
#include <math.h>

// Particles on screen.
#define COUNT 60
// Base particle size in pixels.
#define SIZE 9.0f
// Drag applied to velocity.
#define DRAG 1.6f

/**
 * @brief One particle
 */
typedef struct {
  Vector2 pos; // Center.
  Vector2 vel; // Velocity.
  float life;  // Remaining life, 0..1.
} part_t;

// The particles.
static part_t p[COUNT];
// Drawing kind.
static pshape_t shape = PS_POINT;

/**
 * @brief A fresh particle at the center
 *
 * @param none
 * @return particle
 */
static part_t spawn(void) {
  float a = (float)GetRandomValue(0, 359) * DEG2RAD;
  float sp = (float)GetRandomValue(80, 220);
  return (part_t){{400, 300}, {cosf(a) * sp, sinf(a) * sp}, 1.0f};
}

/**
 * @brief Move, age and respawn one particle
 *
 * @param q particle
 * @param dt seconds
 * @return none
 */
static void step(part_t *q, float dt) {
  q->pos = Vector2Add(q->pos, Vector2Scale(q->vel, dt));
  q->vel = Vector2Scale(q->vel, 1.0f - DRAG * dt);
  q->life -= dt * 0.6f;
  if (q->life <= 0.0f)
    *q = spawn();
}

/**
 * @brief Read the shape keys
 *
 * @param none
 * @return none
 */
static void read_shape(void) {
  if (IsKeyPressed(KEY_ONE))
    shape = PS_POINT;
  if (IsKeyPressed(KEY_TWO))
    shape = PS_STREAK;
  if (IsKeyPressed(KEY_THREE))
    shape = PS_RING;
}

/**
 * @brief Move, age and respawn the particles
 *
 * @param none
 * @return none
 */
static void update(void) {
  float dt = GetFrameTime();
  for (int i = 0; i < COUNT; ++i)
    step(&p[i], dt);
  read_shape();
}

/**
 * @brief Draw a pose with the primitive its shape needs
 *
 * @param shape drawing kind
 * @param d pose
 * @param c color
 * @return none
 */
static void draw_pose(pshape_t shape, pdraw_t d, Color c) {
  if (shape == PS_STREAK)
    DrawLineEx(d.a, d.b, d.radius, c);
  else if (shape == PS_RING)
    DrawCircleLines((int)d.a.x, (int)d.a.y, d.radius, c);
  else
    DrawCircleV(d.a, d.radius, c);
}

/**
 * @brief Draw one particle with the current shape
 *
 * @param q particle
 * @return none
 */
static void draw_one(const part_t *q) {
  pdraw_t d = shape_of(shape, q->pos, q->vel, SIZE, q->life);
  draw_pose(shape, d, Fade(MAROON, d.alpha));
}

/**
 * @brief Draw every particle
 *
 * @param none
 * @return none
 */
static void draw_all(void) {
  for (int i = 0; i < COUNT; ++i)
    draw_one(&p[i]);
}

/**
 * @brief Draw the shape name and the hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  const char *names[] = {"point", "streak", "ring"};
  DrawText(TextFormat("shape: %s", names[shape]), 10, 10, 20, DARKGRAY);
  DrawText("1 point  2 streak  3 ring   Esc quit", 10, 40, 16, GRAY);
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
  draw_all();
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

/**
 * @brief Seed the particles
 *
 * @param none
 * @return none
 */
static void game_init(void) {
  for (int i = 0; i < COUNT; ++i)
    p[i] = spawn();
  SetTargetFPS(60);
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x7D: Shapes");
  game_init();
  loop();
  CloseWindow();
  return 0;
}
