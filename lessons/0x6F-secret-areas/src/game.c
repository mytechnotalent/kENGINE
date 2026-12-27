/**
 * @file game.c
 * @brief Walking a floor plan and discovering secret rooms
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
#include "secrets.h"
#include "raylib.h"

// Cell size in pixels.
#define CELL 80
// Grid size.
#define COLS 10
#define ROWS 5
// Player radius and speed.
#define RADIUS 8.0f
#define SPEED 320.0f

// The plan: '#' walls, '.' floor, 'S' secret.
static const char *PLAN[ROWS] = {"##########", "#....#...#", "#....#.S.#",
                                 "#....#...#", "#.S......#"};
// Secret id per cell, -1 for none.
static int SID[ROWS][COLS];
// Secret tracking.
static secrets_t sec;
// Player position.
static Vector2 pos = {120, 120};

/**
 * @brief Mark one cell if it is a secret
 *
 * @param x column
 * @param y row
 * @param next next id to hand out
 * @return none
 */
static void assign_cell(int x, int y, int *next) {
  SID[y][x] = -1;
  if (PLAN[y][x] != 'S' || *next >= SECRET_MAX)
    return;
  SID[y][x] = *next;
  secrets_mark(&sec, (*next)++);
}

/**
 * @brief Assign ids to the secret cells
 *
 * @param none
 * @return none
 */
static void assign_secrets(void) {
  int next = 1;
  for (int y = 0; y < ROWS; ++y)
    for (int x = 0; x < COLS; ++x)
      assign_cell(x, y, &next);
}

/**
 * @brief Whether a position is inside the walkable plan
 *
 * @param x x in pixels
 * @param y y in pixels
 * @return true when not a wall
 */
static bool free_cell(float x, float y) {
  int cx = (int)(x / CELL), cy = (int)(y / CELL);
  if (cx < 0 || cy < 0 || cx >= COLS || cy >= ROWS)
    return false;
  return PLAN[cy][cx] != '#';
}

/**
 * @brief Take one step if the destination is free
 *
 * @param step change along one axis
 * @return none
 */
static void try_move(Vector2 step) {
  Vector2 t = {pos.x + step.x, pos.y + step.y};
  if (free_cell(t.x, t.y))
    pos = t;
}

/**
 * @brief Move the player with WASD
 *
 * @param dt seconds since the last frame
 * @return none
 */
static void update_player(float dt) {
  float dx = (float)(IsKeyDown(KEY_D) - IsKeyDown(KEY_A)) * SPEED * dt;
  float dy = (float)(IsKeyDown(KEY_S) - IsKeyDown(KEY_W)) * SPEED * dt;
  try_move((Vector2){dx, 0.0f});
  try_move((Vector2){0.0f, dy});
}

/**
 * @brief Advance one frame and record secret entries
 *
 * @param none
 * @return none
 */
static void update(void) {
  update_player(GetFrameTime());
  int cx = (int)(pos.x / CELL), cy = (int)(pos.y / CELL);
  if (SID[cy][cx] >= 0)
    secrets_enter(&sec, SID[cy][cx]);
}

/**
 * @brief Draw one plan cell
 *
 * @param x column
 * @param y row
 * @return none
 */
static void draw_cell(int x, int y) {
  char c = PLAN[y][x];
  Color fill = c == '#' ? DARKGRAY : RAYWHITE;
  if (SID[y][x] >= 0 && sec.found[SID[y][x]])
    fill = GOLD;
  DrawRectangle(x * CELL, y * CELL, CELL, CELL, fill);
}

/**
 * @brief Draw the whole plan
 *
 * @param none
 * @return none
 */
static void draw_map(void) {
  for (int y = 0; y < ROWS; ++y)
    for (int x = 0; x < COLS; ++x)
      draw_cell(x, y);
}

/**
 * @brief Draw the player dot
 *
 * @param none
 * @return none
 */
static void draw_player(void) { DrawCircleV(pos, RADIUS, MAROON); }

/**
 * @brief Draw the secret counter and the hint
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("secrets %d / %d", sec.hits, sec.total), 10, 10, 20,
           DARKGRAY);
  DrawText("WASD move  Esc quit", 10, 40, 16, GRAY);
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

/**
 * @brief Set up the secrets and the frame cap
 *
 * @param none
 * @return none
 */
static void game_init(void) {
  secrets_init(&sec);
  assign_secrets();
  SetTargetFPS(60);
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x6F: Secrets");
  game_init();
  loop();
  CloseWindow();
  return 0;
}
