/**
 * @file game.c
 * @brief The engine tour panels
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
#include "mat3.h"
#include "particles.h"
#include "square.h"
#include "tour.h"
#include "raylib.h"

// Rotation speed in radians per second.
#define SPIN 1.2f
// Particles per second.
#define RATE 60.0f
// Particle lifetime in seconds.
#define LIFE 1.0f
// Particles in one burst.
#define BURST 40

// Tour state.
static tour_t tour;
// Matrix panel angle.
static float angle;
// Particle pool.
static pool_t pool;
// Emission accumulator.
static float emit_acc;

/**
 * @brief Draw the triangle and the line
 *
 * @param none
 * @return none
 */
static void draw_shapes_extra(void) {
  DrawTriangle((Vector2){440, 80}, (Vector2){400, 170}, (Vector2){480, 170},
               SKYBLUE);
  DrawLine(560, 80, 700, 170, MAROON);
}

/**
 * @brief Draw the 2D primitive panel
 *
 * @param none
 * @return none
 */
static void draw_shapes(void) {
  DrawRectangle(60, 80, 160, 90, LIGHTGRAY);
  DrawRectangleLines(60, 80, 160, 90, DARKGRAY);
  DrawCircle(320, 125, 45.0f, ORANGE);
  DrawCircleLines(320, 125, 45.0f, DARKGRAY);
  draw_shapes_extra();
}

/**
 * @brief Draw the matrix panel: a spinning square made of two triangles
 *
 * @param none
 * @return none
 */
static void draw_matrix(void) {
  mat3_t rs = mat3_mul(mat3_rotate(angle), mat3_scale(1.5f, 1.5f));
  Vector2 c[SQUARE_CORNERS];
  square_corners(mat3_mul(mat3_translate(400, 225), rs), 40.0f, c);
  DrawTriangle(c[0], c[1], c[2], MAROON);
  DrawTriangle(c[0], c[2], c[3], MAROON);
  DrawText("T * R * S", 10, 40, 16, GRAY);
}

/**
 * @brief A particle with a random velocity
 *
 * @param at position
 * @param vel velocity
 * @return particle
 */
static particle_t particle_at(Vector2 at, Vector2 vel) {
  return (particle_t){at, vel, LIFE, LIFE, 4.0f, MAROON, false};
}

/**
 * @brief One random particle at the emitter
 *
 * @param none
 * @return particle
 */
static particle_t make_particle(void) {
  Vector2 vel = {(float)GetRandomValue(-120, 120),
                 (float)GetRandomValue(-220, -60)};
  return particle_at((Vector2){400, 300}, vel);
}

/**
 * @brief Emit particles at a steady rate
 *
 * @param dt seconds since the last frame
 * @return none
 */
static void emit(float dt) {
  emit_acc += dt * RATE;
  while (emit_acc >= 1.0f)
    emit_acc -= 1.0f, pool_spawn(&pool, make_particle());
}

/**
 * @brief Emit many particles at once
 *
 * @param none
 * @return none
 */
static void burst(void) {
  for (int i = 0; i < BURST; ++i)
    pool_spawn(&pool, make_particle());
}

/**
 * @brief Draw the text panel
 *
 * @param none
 * @return none
 */
static void draw_text(void) {
  DrawText("raylib default font", 40, 80, 20, DARKGRAY);
  DrawText("scaled 40", 40, 120, 40, MAROON);
  DrawText(TextFormat("fps %d", GetFPS()), 40, 180, 20, GRAY);
}

/**
 * @brief Draw every particle
 *
 * @param none
 * @return none
 */
static void draw_pool(void) { pool_draw(&pool); }

// Panel for each mode, in order.
static void (*const PANELS[])(void) = {draw_shapes, draw_matrix, draw_pool,
                                       draw_text};

/**
 * @brief Draw the selected panel
 *
 * @param none
 * @return none
 */
static void draw_mode(void) {
  int mode = tour.mode;
  if (mode < 0 || mode >= TOUR_MODES)
    return;
  PANELS[mode]();
}

/**
 * @brief Read the mode and burst keys
 *
 * @param none
 * @return none
 */
static void update_keys(void) {
  if (IsKeyPressed(KEY_RIGHT))
    tour_next(&tour);
  if (IsKeyPressed(KEY_LEFT))
    tour_prev(&tour);
  if (IsKeyPressed(KEY_SPACE))
    burst();
}

/**
 * @brief Advance the panels
 *
 * @param none
 * @return none
 */
static void update(void) {
  float dt = GetFrameTime();
  angle += SPIN * dt;
  if (tour.mode == 2)
    emit(dt);
  pool_update(&pool, dt, (Vector2){0, 300}, 0.4f);
  update_keys();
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
  draw_mode();
  DrawText(tour_name(&tour), 10, 10, 20, DARKGRAY);
  DrawText("left/right: mode  space: burst  Esc: quit", 10, 420, 16, GRAY);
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
 * @brief Initialize the tour, the pool and the frame cap
 *
 * @param none
 * @return none
 */
static void game_init(void) {
  tour_init(&tour);
  pool_init(&pool);
  SetTargetFPS(60);
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x3F: Part II Review");
  game_init();
  loop();
  CloseWindow();
  return 0;
}
