/**
 * @file game.c
 * @brief An enemy that routes around walls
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
#include "chase.h"
#include "maze.h"
#include "ticker.h"
#include "raylib.h"

// Fixed simulation step in seconds.
#define TICK_DT (1.0f / 60.0f)
// Most steps taken in one frame.
#define MAX_TICKS 5
// Cell size in pixels.
#define CELL 40
// Seconds between two steps of the player and of the enemy.
#define PLAYER_STEP 0.12f
#define ENEMY_STEP 0.3f

// Distances from the player to every cell.
static field_t field;
// The two walkers.
static walker_t player = {MAZE_PLAYER, 0.0f};
static walker_t enemy = {MAZE_ENEMY, 0.0f};

// The fixed-step clock.
static ticker_t ticker = {TICK_DT, 0.0f, 0};

/**
 * @brief Cell the held keys ask for
 *
 * @param none
 * @return a neighbor of the player, or its own cell
 */
static cell_t wanted_cell(void) {
  int dx = IsKeyDown(KEY_D) - IsKeyDown(KEY_A);
  int dy = IsKeyDown(KEY_S) - IsKeyDown(KEY_W);
  if (dx != 0)
    dy = 0;
  return (cell_t){player.at.x + dx, player.at.y + dy};
}

/**
 * @brief Step the player and flood a new field when it moved
 *
 * @param none
 * @return none
 */
static void move_player(void) {
  cell_t to = wanted_cell();
  walker_tick(&player, TICK_DT);
  if (maze_open(to) && walker_step(&player, to, PLAYER_STEP))
    path_field(&field, &MAZE, player.at);
}

/**
 * @brief Step the enemy one cell down the field
 *
 * @param none
 * @return none
 */
static void move_enemy(void) {
  walker_tick(&enemy, TICK_DT);
  walker_step(&enemy, chase_next(&field, enemy.at), ENEMY_STEP);
}

/**
 * @brief Advance both walkers by one fixed step
 *
 * @param none
 * @return none
 */
static void tick(void) {
  move_player();
  move_enemy();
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
 * @brief Draw one maze cell, a wall or its distance
 *
 * @param c cell
 * @return none
 */
static void draw_cell(cell_t c) {
  int x = c.x * CELL, y = c.y * CELL, d = chase_dist(&field, c);
  if (!maze_open(c))
    DrawRectangle(x, y, CELL, CELL, DARKGRAY);
  else if (d >= 0)
    DrawText(TextFormat("%d", d), x + 14, y + 12, 12, GRAY);
}

/**
 * @brief Draw the walls and the distances
 *
 * @param none
 * @return none
 */
static void draw_maze(void) {
  for (int y = 0; y < MAZE_H_CELLS; ++y)
    for (int x = 0; x < MAZE_W; ++x)
      draw_cell((cell_t){x, y});
}

/**
 * @brief Draw one walker as a square in its cell
 *
 * @param c cell
 * @param color fill color
 * @return none
 */
static void draw_walker(cell_t c, Color color) {
  DrawRectangle(c.x * CELL + 8, c.y * CELL + 8, CELL - 16, CELL - 16, color);
}

/**
 * @brief Draw the readings and the hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("player %d,%d  enemy %d,%d  dist %d", player.at.x,
                      player.at.y, enemy.at.x, enemy.at.y,
                      chase_dist(&field, enemy.at)),
           10, 370, 16, DARKGRAY);
  DrawText("WASD move the player   Esc quit", 10, 390, 16, GRAY);
}

/**
 * @brief Draw the two walkers
 *
 * @param none
 * @return none
 */
static void draw_walkers(void) {
  draw_walker(player.at, DARKBLUE);
  draw_walker(enemy.at, MAROON);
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
  draw_maze();
  draw_walkers();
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x8E: Pathfinding");
  path_field(&field, &MAZE, player.at);
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
