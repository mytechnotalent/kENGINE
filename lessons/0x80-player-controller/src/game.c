/**
 * @file game.c
 * @brief Moving a player over a height map, seen from above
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
#include "player.h"
#include "ticker.h"
#include "raylib.h"
#include "raymath.h"
#include <math.h>

// Fixed simulation step in seconds.
#define TICK_DT (1.0f / 60.0f)
// Most steps taken in one frame.
#define MAX_TICKS 5
// Cell size in pixels.
#define CELL 60
// Grid size.
#define COLS 10
#define ROWS 7
// Turn speed in radians per second.
#define TURN 2.0f

// The level: '#' solid, digits are floor heights in half units.
static const char *const LEVEL[] = {"##########", "#00000000#", "#01111000#",
                                    "#01001020#", "#00001000#", "#00000110#",
                                    "##########"};
// The map.
static const heightmap_t MAP = {COLS, ROWS, LEVEL};
// The player.
static player_t player;
// A jump press waiting for the next step.
static bool want_jump;

// The fixed-step clock.
static ticker_t ticker = {TICK_DT, 0.0f, 0};

/**
 * @brief Color for a cell by its character
 *
 * @param c cell
 * @return fill color
 */
static Color cell_color(char c) {
  if (c == '#')
    return DARKGRAY;
  int h = c - '0';
  return (Color){(unsigned char)(220 - h * 60), (unsigned char)(220 - h * 30),
                 (unsigned char)(200 + h * 10), 255};
}

/**
 * @brief Draw the map
 *
 * @param none
 * @return none
 */
static void draw_map(void) {
  for (int y = 0; y < ROWS; ++y)
    for (int x = 0; x < COLS; ++x) {
      DrawRectangle(x * CELL, y * CELL, CELL, CELL, cell_color(LEVEL[y][x]));
      DrawRectangleLines(x * CELL, y * CELL, CELL, CELL, LIGHTGRAY);
    }
}

/**
 * @brief Draw the player and its facing
 *
 * @param none
 * @return none
 */
static void draw_player(void) {
  Vector2 p = {player.pos.x * (float)CELL, player.pos.y * (float)CELL};
  Vector2 dir = {cosf(player.yaw), sinf(player.yaw)};
  DrawCircleV(p, 6.0f, MAROON);
  DrawLineEx(p, Vector2Add(p, Vector2Scale(dir, 18.0f)), 3.0f, MAROON);
}

/**
 * @brief Build intent from the keyboard
 *
 * @param none
 * @return command
 */
/**
 * @brief This frame's movement direction
 *
 * @param none
 * @return -1..1 on each axis
 */
static Vector2 read_move(void) {
  return (Vector2){(float)(IsKeyDown(KEY_D) - IsKeyDown(KEY_A)),
                   (float)(IsKeyDown(KEY_S) - IsKeyDown(KEY_W))};
}

/**
 * @brief Build one step's intent from the keyboard
 *
 * @param none
 * @return command
 */
static cmd_t read_cmd(void) {
  cmd_t c;
  c.move = read_move();
  c.look = (float)(IsKeyDown(KEY_RIGHT) - IsKeyDown(KEY_LEFT)) * TURN * TICK_DT;
  c.jump = want_jump;
  want_jump = false;
  return c;
}

/**
 * @brief Remember a jump press until a step uses it
 *
 * @param none
 * @return none
 */
static void read_keys(void) {
  want_jump = want_jump || IsKeyPressed(KEY_SPACE);
}

/**
 * @brief Advance the player by one fixed step
 *
 * @param none
 * @return none
 */
static void tick(void) {
  cmd_t c = read_cmd();
  player_update(&player, &c, &MAP, TICK_DT);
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
 * @brief Draw the height and state
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("z %.2f  %s  yaw %.0f", player.z,
                      player.grounded ? "grounded" : "air",
                      player.yaw * RAD2DEG),
           10, 427, 16, DARKGRAY);
  DrawText("WASD move  arrows look  Space jump  Esc quit", 250, 427, 16, GRAY);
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
  draw_map();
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x80: Player");
  player_init(&player, (Vector2){2.5f, 2.5f});
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
