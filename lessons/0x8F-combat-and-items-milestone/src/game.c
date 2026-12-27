/**
 * @file game.c
 * @brief The full combat loop in one window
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
#include "combat.h"
#include "ticker.h"
#include "raylib.h"
#include "raymath.h"

// Fixed simulation step in seconds.
#define TICK_DT (1.0f / 60.0f)
// Most steps taken in one frame.
#define MAX_TICKS 5
// Seconds the line of a shot stays visible.
#define TRACE 0.08f

// The combat state.
static combat_t combat;
// Seconds left to draw the last shot.
static float trace;

// The fixed-step clock.
static ticker_t ticker = {TICK_DT, 0.0f, 0};

/**
 * @brief Build the command from the keyboard and the mouse
 *
 * @param none
 * @return command
 */
static combat_cmd_t read_cmd(void) {
  Vector2 move = {(float)(IsKeyDown(KEY_D) - IsKeyDown(KEY_A)),
                  (float)(IsKeyDown(KEY_S) - IsKeyDown(KEY_W))};
  bool fire = IsKeyDown(KEY_SPACE) || IsMouseButtonDown(MOUSE_BUTTON_LEFT);
  bool rocket = IsKeyDown(KEY_E) || IsMouseButtonDown(MOUSE_BUTTON_RIGHT);
  return (combat_cmd_t){move, GetMousePosition(), fire, rocket};
}

/**
 * @brief Restart on R
 *
 * @param none
 * @return none
 */
static void read_keys(void) {
  if (IsKeyPressed(KEY_R))
    combat_init(&combat);
}

/**
 * @brief Advance the loop one step and notice a new shot
 *
 * @param none
 * @return none
 */
static void tick(void) {
  combat_cmd_t cmd = read_cmd();
  int before = combat.pl.ammo;
  combat_update(&combat, &cmd, TICK_DT);
  trace = Clamp(trace - TICK_DT, 0.0f, TRACE);
  if (combat.pl.ammo < before)
    trace = TRACE;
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
 * @brief Draw one cell sized square
 *
 * @param x left
 * @param y top
 * @param c color
 * @return none
 */
static void draw_cell(float x, float y, Color c) {
  DrawRectangleV((Vector2){x, y}, (Vector2){CELL, CELL}, c);
}

/**
 * @brief Draw every wall cell
 *
 * @param none
 * @return none
 */
static void draw_walls(void) {
  hs_box_t boxes[LEVEL_BOXES];
  int n = level_boxes(&combat.level, boxes);
  for (int i = 0; i < n; ++i)
    draw_cell(boxes[i].min.x, boxes[i].min.y, DARKGRAY);
}

/**
 * @brief Draw the door, red until it is open
 *
 * @param none
 * @return none
 */
static void draw_door(void) {
  bool open = combat.level.door.open;
  cell_t d = DOOR_CELL;
  draw_cell((float)d.x * CELL, (float)d.y * CELL,
            open ? Fade(GREEN, 0.3f) : RED);
}

/**
 * @brief Draw one item while it lies there
 *
 * @param p item
 * @return none
 */
static void draw_item(const pickup_t *p) {
  static const Color colors[PICK_KINDS] = {MAROON, GOLD, PURPLE};
  if (pickup_visible(p))
    DrawRectangle((int)p->pos.x - 8, (int)p->pos.y - 8, 16, 16,
                  colors[p->kind]);
}

/**
 * @brief Draw the items and the key
 *
 * @param none
 * @return none
 */
static void draw_items(void) {
  for (int i = 0; i < ITEMS; ++i)
    draw_item(&combat.items[i]);
  if (!keys_has(&combat.keys, KEY_RED))
    DrawPoly(combat.key_at, 4, 9.0f, 0.0f, RED);
}

/**
 * @brief Draw the enemies, colored by their state
 *
 * @param none
 * @return none
 */
static void draw_enemies(void) {
  static const Color colors[ENEMY_STATES] = {GRAY, MAROON, RED, BLANK};
  for (int i = 0; i < ENEMIES; ++i)
    DrawCircleV(combat.enemies[i].pos, 14.0f, colors[combat.enemies[i].state]);
}

/**
 * @brief Draw the shot line and the rocket
 *
 * @param none
 * @return none
 */
static void draw_shots(void) {
  Vector2 end = {combat.shot.p.x, combat.shot.p.y};
  Vector2 rocket = {combat.rocket.pos.x, combat.rocket.pos.y};
  if (trace > 0.0f && combat.shot.hit)
    DrawLineEx(combat.at, end, 2.0f, ORANGE);
  if (combat.rocket.alive)
    DrawCircleV(rocket, 5.0f, BLACK);
}

/**
 * @brief Draw the player square
 *
 * @param none
 * @return none
 */
static void draw_player(void) {
  DrawRectangle((int)combat.at.x - 10, (int)combat.at.y - 10, 20, 20, DARKBLUE);
}

/**
 * @brief Word for the end of the fight
 *
 * @param none
 * @return WON, LOST or nothing
 */
static const char *verdict(void) {
  if (combat_won(&combat))
    return "WON";
  return combat_lost(&combat) ? "LOST" : "";
}

/**
 * @brief Draw the readings and the hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  const health_t *h = &combat.pl.health;
  DrawText(TextFormat("hp %.0f  armor %.0f  shells %d  %s", h->hp, h->armor,
                      combat.pl.ammo, verdict()),
           10, 405, 16, DARKGRAY);
  DrawText("WASD move  Click fire  E rocket  R reset  Esc quit", 10, 427, 16,
           GRAY);
}

/**
 * @brief Draw the level and everything in it
 *
 * @param none
 * @return none
 */
static void draw_scene(void) {
  draw_walls(), draw_door();
  draw_items();
  draw_enemies();
  draw_shots();
  draw_player();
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x8F: Combat");
  combat_init(&combat);
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
