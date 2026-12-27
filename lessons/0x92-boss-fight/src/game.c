/**
 * @file game.c
 * @brief A boss with three phases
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
#include "boss.h"
#include "health.h"
#include "volley.h"
#include "ticker.h"
#include "raylib.h"
#include "raymath.h"

// Fixed simulation step in seconds.
#define TICK_DT (1.0f / 60.0f)
// Most steps taken in one frame.
#define MAX_TICKS 5
// Player speed in pixels per second.
#define SPEED 200.0f
// Damage of one boss shot and of one melee hit.
#define SHOT_DAMAGE 8.0f
#define MELEE_DAMAGE 20.0f

// The boss and the player.
static boss_t boss;
static Vector2 player;
static health_t health;
// The boss shots in flight.
static volley_t volley;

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
 * @brief Start the fight from the beginning
 *
 * @param none
 * @return none
 */
static void reset(void) {
  player = (Vector2){150, 225};
  health_init(&health, 100.0f, 0.0f, 0.0f);
  boss_init(&boss, (Vector2){650, 225}, 100.0f);
  volley_init(&volley);
}

/**
 * @brief Read the hurt and reset keys
 *
 * @param none
 * @return none
 */
static void read_keys(void) {
  if (IsKeyPressed(KEY_SPACE) && !health_dead(&health))
    boss_hurt(&boss, 5.0f);
  if (IsKeyPressed(KEY_R))
    reset();
}

/**
 * @brief Turn a boss strike into shots or damage
 *
 * @param s strike
 * @return none
 */
static void apply_strike(strike_t s) {
  if (s == STRIKE_SHOT)
    volley_fire(&volley, boss.pos, player, 1);
  else if (s == STRIKE_FAN)
    volley_fire(&volley, boss.pos, player, 3);
  else if (s == STRIKE_MELEE)
    health_damage(&health, MELEE_DAMAGE);
}

/**
 * @brief Advance the fight one step until somebody is dead
 *
 * @param none
 * @return none
 */
static void tick(void) {
  if (health_dead(&health) || boss_dead(&boss))
    return;
  move_player();
  apply_strike(boss_update(&boss, player, TICK_DT));
  int hits = volley_update(&volley, player, TICK_DT);
  health_damage(&health, SHOT_DAMAGE * (float)hits);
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
 * @brief Color of the boss by phase
 *
 * @param p phase
 * @return color
 */
static Color phase_color(phase_t p) {
  if (p == PHASE_ONE)
    return MAROON;
  if (p == PHASE_TWO)
    return ORANGE;
  return p == PHASE_THREE ? RED : GRAY;
}

/**
 * @brief Draw the boss disc and its telegraph
 *
 * @param b boss
 * @return none
 */
static void draw_boss(const boss_t *b) {
  DrawCircleV(b->pos, 30.0f, phase_color(b->phase));
  if (boss_telegraph(b))
    DrawCircleLines((int)b->pos.x, (int)b->pos.y, 50.0f, RED);
}

/**
 * @brief Draw the boss shots in flight
 *
 * @param none
 * @return none
 */
static void draw_shots(void) {
  for (int i = 0; i < VOLLEY_MAX; ++i)
    if (volley.shots[i].alive)
      DrawCircle((int)volley.shots[i].pos.x, (int)volley.shots[i].pos.y, 5.0f,
                 BLACK);
}

/**
 * @brief Draw the player square
 *
 * @param none
 * @return none
 */
static void draw_player(void) {
  Vector2 half = {VOLLEY_BODY, VOLLEY_BODY};
  Vector2 corner = Vector2Subtract(player, half);
  DrawRectangleV(corner, Vector2Scale(half, 2.0f), DARKBLUE);
}

/**
 * @brief Draw the health bar
 *
 * @param none
 * @return none
 */
static void draw_bar(void) {
  float frac = boss.hp / boss.max_hp;
  DrawRectangle(300, 400, (int)(200 * frac), 12, MAROON);
  DrawRectangleLines(300, 400, 200, 12, DARKGRAY);
}

/**
 * @brief What to say when the fight is over
 *
 * @param none
 * @return message, empty while fighting
 */
static const char *verdict(void) {
  if (boss_dead(&boss))
    return "  YOU WIN";
  return health_dead(&health) ? "  YOU DIED, press R" : "";
}

/**
 * @brief Draw the readings and the hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  const char *names[] = {"one", "two", "three", "dead"};
  DrawText(TextFormat("phase %s  boss %.0f / %.0f  you %.0f%s",
                      names[boss.phase], boss.hp, boss.max_hp, health.hp,
                      verdict()),
           10, 10, 16, DARKGRAY);
  DrawText("WASD move  Space: hurt 5  R: reset  Esc quit", 10, 30, 16, GRAY);
}

/**
 * @brief Draw one frame
 *
 * @param none
 * @return none
 */
static void draw_scene(void) {
  draw_boss(&boss);
  draw_shots();
  draw_player();
  draw_bar();
  draw_hud();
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x92: Boss");
  reset();
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
