/**
 * @file game.c
 * @brief Jumping with a buffer and coyote time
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
#include "body.h"
#include "inputbuf.h"
#include "raylib.h"
#include "raymath.h"

// World scale.
#define SCALE 60.0f
// Ground line.
#define GROUND ((float)SCREEN_H - 20.0f)
// Player.
#define HALF 10.0f
#define SPEED 260.0f
#define COYOTE 0.1f
#define COOLDOWN 0.5f
#define BUFFER 0.15f
#define JUMP_SPEED 8.0f
// The buffered action.
#define ACT_JUMP 1

// Player position and physics.
static float px = 100.0f;
static body_t body = {1.0f, 0.0f, false};
// Buffered presses.
static inputbuf_t buf;
// Seconds airborne and cooldown left.
static float air, cooldown;

/**
 * @brief Floor height at a position, a ledge at x = 500
 *
 * @param x position
 * @return height
 */
static float floor_at(float x) { return x < 500.0f ? 1.0f : 0.0f; }

/**
 * @brief Screen y of a world height
 *
 * @param h height
 * @return pixel row
 */
static float screen_y(float h) { return GROUND - h * SCALE; }

/**
 * @brief Move the player and record jumps
 *
 * @param dt seconds since the last frame
 * @return none
 */
static void update_player(float dt) {
  float d = (float)(IsKeyDown(KEY_D) - IsKeyDown(KEY_A));
  px = Clamp(px + d * SPEED * dt, HALF, (float)SCREEN_W - HALF);
  if (IsKeyPressed(KEY_SPACE))
    buf_push(&buf, ACT_JUMP, BUFFER);
}

/**
 * @brief Age the coyote timer and the cooldown
 *
 * @param dt seconds since the last frame
 * @return none
 */
static void age_jump(float dt) {
  air = body.grounded ? 0.0f : air + dt;
  cooldown = cooldown > 0.0f ? cooldown - dt : 0.0f;
}

/**
 * @brief Jump when the buffer, coyote time and cooldown allow
 *
 * @param dt seconds since the last frame
 * @return none
 */
static void update_jump(float dt) {
  age_jump(dt);
  if (!body.grounded && air >= COYOTE)
    return;
  if (cooldown > 0.0f || !buf_consume(&buf, ACT_JUMP))
    return;
  body.vz = JUMP_SPEED, body.grounded = false, cooldown = COOLDOWN;
}

/**
 * @brief Advance one frame
 *
 * @param none
 * @return none
 */
static void update(void) {
  float dt = GetFrameTime();
  buf_age(&buf, dt);
  update_player(dt);
  body_step(&body, (bounds_t){floor_at(px), 5.0f}, dt);
  update_jump(dt);
}

/**
 * @brief Draw one floor slab
 *
 * @param x left
 * @param w width
 * @param h height
 * @return none
 */
static void slab(float x, float w, float h) {
  DrawRectangle((int)x, (int)screen_y(h), (int)w, 20, DARKGREEN);
}

/**
 * @brief Draw the two floor levels and the step
 *
 * @param none
 * @return none
 */
static void draw_world(void) {
  slab(0.0f, 500.0f, 1.0f);
  slab(500.0f, (float)SCREEN_W - 500.0f, 0.0f);
  DrawLine(500, (int)screen_y(1.0f), 500, (int)screen_y(0.0f), DARKGREEN);
}

/**
 * @brief Draw the player
 *
 * @param none
 * @return none
 */
static void draw_player(void) {
  DrawRectangle((int)(px - HALF), (int)screen_y(body.z + BODY_HEIGHT),
                (int)(2 * HALF), (int)(BODY_HEIGHT * SCALE), MAROON);
}

/**
 * @brief Draw the state and a buffer bar
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("z %.2f  %s  air %.2f  cd %.2f", body.z,
                      body.grounded ? "ground" : "air", air, cooldown),
           10, 10, 16, DARKGRAY);
  DrawRectangle(10, 40, (int)(buf_time(&buf, ACT_JUMP) / BUFFER * 120.0f), 8,
                MAROON);
  DrawText("Space jump  A/D move  Esc quit", 10, 60, 16, GRAY);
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
  draw_world();
  draw_player();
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x79: Input Buffer");
  buf_init(&buf);
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
