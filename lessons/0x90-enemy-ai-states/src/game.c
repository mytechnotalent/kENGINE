/**
 * @file game.c
 * @brief An enemy with five states on a patrol route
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
#include "ai.h"
#include "ticker.h"
#include "raylib.h"
#include "raymath.h"

// Fixed simulation step in seconds.
#define TICK_DT (1.0f / 60.0f)
// Most steps taken in one frame.
#define MAX_TICKS 5
// Player speed in pixels per second.
#define SPEED 200.0f

// The AI and the player.
static ai_t ai;
static Vector2 player = {400, 225};
// Patrol route.
static const Vector2 PTS[] = {{120, 120}, {680, 120}, {680, 330}, {120, 330}};

// The fixed-step clock.
static ticker_t ticker = {TICK_DT, 0.0f, 0};

/**
 * @brief Move the player with the keys, inside the window
 *
 * @param none
 * @return none
 */
static void move_player(void) {
  Vector2 d = {(float)(IsKeyDown(KEY_D) - IsKeyDown(KEY_A)),
               (float)(IsKeyDown(KEY_S) - IsKeyDown(KEY_W))};
  player.x = Clamp(player.x + d.x * SPEED * TICK_DT, 0.0f, SCREEN_W);
  player.y = Clamp(player.y + d.y * SPEED * TICK_DT, 0.0f, SCREEN_H);
}

/**
 * @brief Whether the player is in the AI's sight
 *
 * @param none
 * @return true when close enough
 */
static bool seen(void) { return ai_dist(ai.pos, player) <= AI_SIGHT; }

/**
 * @brief Move the player and update the AI one step
 *
 * @param none
 * @return none
 */
static void tick(void) {
  move_player();
  ai_update(&ai, player, seen(), TICK_DT);
}

/**
 * @brief Run the fixed steps this frame owes
 *
 * @param none
 * @return none
 */
static void update(void) {
  int steps = ticker_update(&ticker, GetFrameTime(), MAX_TICKS);
  for (int i = 0; i < steps; ++i)
    tick();
}

/**
 * @brief Color of the AI by state
 *
 * @param s state
 * @return color
 */
static Color state_color(ai_state_t s) {
  return s == AI_CHASE    ? MAROON
         : s == AI_ATTACK ? RED
         : s == AI_ALERT  ? ORANGE
         : s == AI_SEARCH ? SKYBLUE
                          : GRAY;
}

/**
 * @brief Draw the AI disc, its sight ring and its target line
 *
 * @param a ai
 * @return none
 */
static void draw_ai(const ai_t *a) {
  DrawCircleV(a->pos, 14.0f, state_color(a->state));
  DrawCircleLines((int)a->pos.x, (int)a->pos.y, AI_SIGHT, LIGHTGRAY);
  DrawCircleLines((int)a->pos.x, (int)a->pos.y, AI_HEAR, Fade(ORANGE, 0.5f));
  if (a->state == AI_CHASE || a->state == AI_ATTACK)
    DrawLineV(a->pos, player, MAROON);
}

/**
 * @brief Draw the waypoints
 *
 * @param none
 * @return none
 */
static void draw_waypoints(void) {
  for (int i = 0; i < 4; ++i)
    DrawCircleLines((int)PTS[i].x, (int)PTS[i].y, 6.0f, GRAY);
}

/**
 * @brief Draw the player square
 *
 * @param none
 * @return none
 */
static void draw_player(void) {
  Vector2 corner = {player.x - 6.0f, player.y - 6.0f};
  DrawRectangleV(corner, (Vector2){12, 12}, DARKBLUE);
}

/**
 * @brief Draw the scene
 *
 * @param none
 * @return none
 */
static void draw_scene(void) {
  draw_waypoints();
  draw_ai(&ai);
  draw_player();
}

/**
 * @brief Draw the state readings and the hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  const char *names[] = {"patrol", "alert", "chase", "search", "attack"};
  DrawText(TextFormat("state %s  timer %.2f  patrol %d", names[ai.state],
                      ai.timer, ai.patrol),
           10, 10, 16, DARKGRAY);
  DrawText("WASD move   Esc quit", 10, 30, 16, GRAY);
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
  draw_scene();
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x90: AI States");
  ai_init(&ai, (Vector2){120, 120}, PTS, 4);
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
