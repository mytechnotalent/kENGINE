/**
 * @file game.c
 * @brief One enemy chasing, attacking and dying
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
#include "enemy.h"
#include "ticker.h"
#include "raylib.h"
#include "raymath.h"

// Fixed simulation step in seconds.
#define TICK_DT (1.0f / 60.0f)
// Most steps taken in one frame.
#define MAX_TICKS 5
// Player speed in pixels per second.
#define SPEED 200.0f

// The enemy and the player's position.
static enemy_t enemy;
static Vector2 player = {400, 225};
// Swings that have landed on the player.
static int hits;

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
 * @brief Put the enemy and the player back
 *
 * @param none
 * @return none
 */
static void reset(void) {
  enemy_init(&enemy, (Vector2){600, 225}, 10.0f, 180.0f, 30.0f);
  player = (Vector2){400, 225};
  hits = 0;
}

/**
 * @brief Read the hurt and reset keys
 *
 * @param none
 * @return none
 */
static void read_keys(void) {
  if (IsKeyPressed(KEY_SPACE))
    enemy.hp -= 3.0f;
  if (IsKeyPressed(KEY_R))
    reset();
}

/**
 * @brief Move the player and update the enemy one step
 *
 * @param none
 * @return none
 */
static void tick(void) {
  move_player();
  hits += enemy_update(&enemy, player, TICK_DT);
}

/**
 * @brief Run the fixed steps this frame owes
 *
 * @param none
 * @return none
 */
static void update(void) {
  read_keys();
  int steps = ticker_update(&ticker, GetFrameTime(), MAX_TICKS);
  for (int i = 0; i < steps; ++i)
    tick();
}

/**
 * @brief Color of the enemy by state
 *
 * @param s state
 * @return color
 */
static Color state_color(enemy_state_t s) {
  if (s == ES_CHASE)
    return MAROON;
  if (s == ES_ATTACK)
    return RED;
  return s == ES_DEAD ? GRAY : LIGHTGRAY;
}

/**
 * @brief Draw the enemy disc and its name
 *
 * @param e enemy
 * @return none
 */
static void draw_enemy(const enemy_t *e) {
  DrawCircleV(e->pos, 14.0f, state_color(e->state));
  DrawCircleLines((int)e->pos.x, (int)e->pos.y, (int)e->sight, LIGHTGRAY);
  DrawCircleLines((int)e->pos.x, (int)e->pos.y, (int)e->range,
                  state_color(e->state));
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
 * @brief Draw the player marker, the enemy and its rings
 *
 * @param none
 * @return none
 */
static void draw_scene(void) {
  DrawCircleLines((int)player.x, (int)player.y, 4.0f, DARKBLUE);
  draw_enemy(&enemy);
  draw_player();
}

/**
 * @brief Draw the state readings
 *
 * @param none
 * @return none
 */
static void draw_state(void) {
  const char *names[] = {"idle", "chase", "attack", "dead"};
  DrawText(TextFormat("state %s  hp %.0f  dist %.0f  hits %d",
                      names[enemy.state], enemy.hp,
                      enemy_dist(enemy.pos, player), hits),
           10, 10, 16, DARKGRAY);
}

/**
 * @brief Draw the state readings and the hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  draw_state();
  DrawText("WASD move  Space: hurt enemy  R: reset  Esc quit", 10, 30, 16,
           GRAY);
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x8D: Enemy FSM");
  reset();
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
