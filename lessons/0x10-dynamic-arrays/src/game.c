/**
 * @file game.c
 * @brief A growing swarm of bodies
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
#include "darray.h"
#include "raylib.h"
#include "raymath.h"

// Body radius in pixels.
#define RADIUS 8.0f
// Speed range in pixels per second.
#define SPEED 160

/**
 * @brief One moving circle
 */
typedef struct {
  Vector2 pos; // Center in screen pixels.
  Vector2 vel; // Velocity in pixels per second.
  Color color; // Fill color.
} body_t;

// Every body in the world.
static darray_t bodies;

/**
 * @brief Build a random opaque color
 *
 * @param none
 * @return color with full alpha
 */
static Color random_color(void) {
  return (Color){(unsigned char)GetRandomValue(0, 255),
                 (unsigned char)GetRandomValue(0, 255),
                 (unsigned char)GetRandomValue(0, 255), 255};
}

/**
 * @brief Build one body at a position
 *
 * @param pos center in screen pixels
 * @return new body
 */
static body_t make_body(Vector2 pos) {
  body_t b;
  b.pos = pos;
  b.vel = (Vector2){(float)GetRandomValue(-SPEED, SPEED),
                    (float)GetRandomValue(-SPEED, SPEED)};
  b.color = random_color();
  return b;
}

/**
 * @brief Reverse a velocity and pull a coordinate back inside
 *
 * @param pos coordinate
 * @param vel velocity on that axis
 * @param min smallest allowed value
 * @param max largest allowed value
 * @return none
 */
static void bounce(float *pos, float *vel, float min, float max) {
  if (*pos < min || *pos > max)
    *vel = -*vel, *pos = Clamp(*pos, min, max);
}

/**
 * @brief Move one body and bounce it off the window
 *
 * @param b body
 * @param dt seconds since the last frame
 * @param area window rectangle
 * @return none
 */
static void update_body(body_t *b, float dt, Rectangle area) {
  b->pos.x += b->vel.x * dt;
  b->pos.y += b->vel.y * dt;
  bounce(&b->pos.x, &b->vel.x, area.x, area.x + area.width);
  bounce(&b->pos.y, &b->vel.y, area.y, area.y + area.height);
}

/**
 * @brief Move every body
 *
 * @param dt seconds since the last frame
 * @return none
 */
static void update_bodies(float dt) {
  Rectangle area = {0.0f, 0.0f, (float)SCREEN_W, (float)SCREEN_H};
  for (int i = 0; i < bodies.count; ++i)
    update_body(darray_at(&bodies, i), dt, area);
}

/**
 * @brief Add one body at a position
 *
 * @param pos center in screen pixels
 * @return none
 */
static void spawn(Vector2 pos) {
  body_t b = make_body(pos);
  darray_push(&bodies, &b);
}

/**
 * @brief Advance one frame
 *
 * @param none
 * @return none
 */
static void update(void) {
  float dt = GetFrameTime();
  if (IsMouseButtonDown(MOUSE_BUTTON_LEFT))
    spawn(GetMousePosition());
  if (IsKeyPressed(KEY_R))
    darray_clear(&bodies);
  update_bodies(dt);
}

/**
 * @brief Draw every body
 *
 * @param none
 * @return none
 */
static void draw_bodies(void) {
  for (int i = 0; i < bodies.count; ++i) {
    body_t *b = darray_at(&bodies, i);
    DrawCircleV(b->pos, RADIUS, b->color);
  }
}

/**
 * @brief Draw the array statistics and the key hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("count: %d   capacity: %d   data: %p", bodies.count,
                      bodies.capacity, bodies.data),
           10, 10, 16, DARKGRAY);
  DrawText("hold click: spawn   R: clear   Esc: quit", 10, 30, 16, GRAY);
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
  draw_bodies();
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
 * @brief Set up the array and the frame cap
 *
 * @param none
 * @return none
 */
static void game_init(void) {
  darray_init(&bodies, sizeof(body_t));
  SetTargetFPS(60);
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x10: Dynamic Arrays");
  game_init();
  loop();
  darray_free(&bodies);
  CloseWindow();
  return 0;
}
