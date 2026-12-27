/**
 * @file game.c
 * @brief Three kinds of enemy in one arena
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
#include "health.h"
#include "types.h"
#include "ticker.h"
#include "raylib.h"
#include "raymath.h"

// Fixed simulation step in seconds.
#define TICK_DT (1.0f / 60.0f)
// Most steps taken in one frame.
#define MAX_TICKS 5
// Player speed in pixels per second.
#define SPEED 200.0f
// Number of enemies.
#define N 3

// The enemies and the player.
static typed_t enemies[N];
static Vector2 player;
static health_t health;

// The fixed-step clock.
static ticker_t ticker = {TICK_DT, 0.0f, 0};

/**
 * @brief Place one enemy of a kind
 *
 * @param i index
 * @param kind kind
 * @param pos position
 * @return none
 */
static void place(int i, type_kind_t kind, Vector2 pos) {
  typed_init(&enemies[i], kind, pos);
}

/**
 * @brief Place the player in the middle of three enemies
 *
 * @param none
 * @return none
 */
static void place_all(void) {
  player = (Vector2){400, 225};
  health_init(&health, 100.0f, 0.0f, 0.0f);
  place(0, TYPE_GRUNT, (Vector2){150, 120});
  place(1, TYPE_IMP, (Vector2){700, 120});
  place(2, TYPE_DEMON, (Vector2){400, 400});
}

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
 * @brief Distance from the player to an enemy
 *
 * @param i enemy index
 * @return pixels
 */
static float enemy_dist(int i) { return typed_dist(enemies[i].pos, player); }

/**
 * @brief The nearest living enemy
 *
 * @param none
 * @return index, -1 when all are dead
 */
static int find_nearest(void) {
  int best = -1;
  float best_d = 1e9f;
  for (int i = 0; i < N; ++i)
    if (enemies[i].alive && enemy_dist(i) < best_d)
      best = i, best_d = enemy_dist(i);
  return best;
}

/**
 * @brief Hurt the nearest living enemy
 *
 * @param none
 * @return none
 */
static void hurt_nearest(void) {
  int best = find_nearest();
  if (best >= 0)
    typed_hurt(&enemies[best], 10.0f);
}

/**
 * @brief Read the hurt and reset keys
 *
 * @param none
 * @return none
 */
static void read_keys(void) {
  if (IsKeyPressed(KEY_SPACE))
    hurt_nearest();
  if (IsKeyPressed(KEY_R))
    place_all();
}

/**
 * @brief Move the player and collect the damage of one step
 *
 * @param none
 * @return none
 */
static void tick(void) {
  if (health_dead(&health))
    return;
  move_player();
  for (int i = 0; i < N; ++i)
    health_damage(&health, typed_update(&enemies[i], player, TICK_DT));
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
 * @brief Color of an enemy by kind
 *
 * @param k kind
 * @return color
 */
static Color kind_color(type_kind_t k) { return TYPE_STATS[k].color; }

/**
 * @brief Draw one enemy
 *
 * @param i index
 * @return none
 */
static void draw_enemy(int i) {
  if (!enemies[i].alive)
    return;
  Color c = kind_color(enemies[i].kind);
  DrawCircleV(enemies[i].pos, 12.0f, c);
  DrawCircleLines((int)enemies[i].pos.x, (int)enemies[i].pos.y,
                  (int)enemies[i].stats.sight, LIGHTGRAY);
}

/**
 * @brief Draw the enemies
 *
 * @param none
 * @return none
 */
static void draw_enemies(void) {
  for (int i = 0; i < N; ++i)
    draw_enemy(i);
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
 * @brief Draw the enemy health line
 *
 * @param none
 * @return none
 */
static void draw_enemy_hp(void) {
  DrawText(TextFormat("grunt hp %.0f  imp hp %.0f  demon hp %.0f",
                      enemies[0].hp, enemies[1].hp, enemies[2].hp),
           10, 10, 16, DARKGRAY);
}

/**
 * @brief Draw the readings and the hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  const char *end = health_dead(&health) ? "  dead, press R" : "";
  draw_enemy_hp();
  DrawText("WASD move  Space: hurt nearest  R: reset  Esc quit", 10, 30, 16,
           GRAY);
  DrawText(TextFormat("your hp %.0f%s", health.hp, end), 10, 50, 16, MAROON);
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
  draw_player();
  draw_enemies();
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x91: Three Types");
  place_all();
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
