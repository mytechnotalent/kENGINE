/**
 * @file game.c
 * @brief A tagged floor plan where tags fire triggers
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
#include "triggers.h"
#include "raylib.h"
#include "raymath.h"

// Cell size in pixels.
#define CELLW 80
#define CELLH 56
// Grid size.
#define COLS 10
#define ROWS 8
// Player speed.
#define SPEED 320.0f
// Number of tags.
#define TAG_MAX 4

// Tag per cell, row-major.
static const int TAGS[ROWS][COLS] = {
    {0, 0, 1, 1, 0, 0, 2, 2, 0, 0}, {0, 0, 1, 1, 0, 0, 2, 2, 0, 0},
    {3, 3, 0, 0, 0, 0, 0, 0, 3, 3}, {3, 3, 0, 0, 0, 0, 0, 0, 3, 3},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
};
// The trigger table.
static triggers_t trig;
// Tag state.
static bool opened[TAG_MAX], lit[TAG_MAX];
// Last cell tag, to fire walk triggers on entry.
static int last_tag;
// Player position.
static Vector2 pos = {40, 40};
// Actions fired last.
static int actions[TRIGGER_MAX];
static int action_count;

/**
 * @brief Tag at a cell, 0 outside
 *
 * @param cx column
 * @param cy row
 * @return tag
 */
static int tag_at(int cx, int cy) {
  if (cx < 0 || cy < 0 || cx >= COLS || cy >= ROWS)
    return 0;
  return TAGS[cy][cx];
}

/**
 * @brief Apply one action to a tag
 *
 * @param tag tag
 * @param action action id
 * @return none
 */
static void apply(int tag, int action) {
  if (tag <= 0 || tag >= TAG_MAX)
    return;
  if (action == 0)
    opened[tag] = true;
  else
    lit[tag] = true;
}

/**
 * @brief Fire a trigger and apply its actions to the tag
 *
 * @param kind event kind
 * @param tag tag under the player
 * @return none
 */
static void fire(trigger_kind_t kind, int tag) {
  int n = triggers_fire(&trig, kind, tag, actions, TRIGGER_MAX);
  action_count += n;
  for (int i = 0; i < n; ++i)
    apply(tag, actions[i]);
}

/**
 * @brief Fire walk triggers when the player enters a tagged area
 *
 * @param tag tag under the player
 * @return none
 */
static void update_walk(int tag) {
  if (triggers_enter(&last_tag, tag))
    fire(TRIGGER_WALK, tag);
}

/**
 * @brief Move the player with WASD
 *
 * @param dt seconds since the last frame
 * @return none
 */
static void update_player(float dt) {
  pos.x += ((float)IsKeyDown(KEY_D) - (float)IsKeyDown(KEY_A)) * SPEED * dt;
  pos.y += ((float)IsKeyDown(KEY_S) - (float)IsKeyDown(KEY_W)) * SPEED * dt;
  pos.x = Clamp(pos.x, 0, (float)SCREEN_W - 1);
  pos.y = Clamp(pos.y, 0, (float)SCREEN_H - 1);
}

/**
 * @brief One demo frame
 *
 * @param none
 * @return none
 */
static void update(void) {
  update_player(GetFrameTime());
  int tag = tag_at((int)(pos.x / CELLW), (int)(pos.y / CELLH));
  update_walk(tag);
  if (IsKeyPressed(KEY_E))
    fire(TRIGGER_USE, tag);
}

/**
 * @brief Fill color for a cell tag
 *
 * @param tag tag, 0 for none
 * @return color
 */
static Color cell_color(int tag) {
  Color c = tag == 0 ? RAYWHITE : (Color){210, 210, 230, 255};
  if (tag > 0 && opened[tag])
    c = LIME;
  if (tag > 0 && lit[tag])
    c = (Color){255, 220, 120, 255};
  return c;
}

/**
 * @brief Draw one tagged cell
 *
 * @param x column
 * @param y row
 * @return none
 */
static void draw_cell(int x, int y) {
  int tag = TAGS[y][x];
  DrawRectangle(x * CELLW, y * CELLH, CELLW, CELLH, cell_color(tag));
  DrawText(TextFormat("%d", tag), x * CELLW + 34, y * CELLH + 18, 20,
           tag > 0 ? DARKGRAY : LIGHTGRAY);
}

/**
 * @brief Draw the whole grid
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
static void draw_player(void) { DrawCircleV(pos, 8.0f, MAROON); }

/**
 * @brief Draw the counters and the hint
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("actions: %d   triggers: %d", action_count, trig.count),
           10, SCREEN_H - 40, 16, DARKGRAY);
  DrawText("WASD move   E use   Esc quit", 10, SCREEN_H - 20, 16, GRAY);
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
 * @brief Set up the triggers and the frame cap
 *
 * @param none
 * @return none
 */
static void game_init(void) {
  triggers_init(&trig);
  triggers_add(&trig, (trigger_t){TRIGGER_WALK, 1, 0, false, false});
  triggers_add(&trig, (trigger_t){TRIGGER_WALK, 2, 1, true, false});
  triggers_add(&trig, (trigger_t){TRIGGER_USE, 3, 0, false, false});
  SetTargetFPS(60);
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x6D: Triggers");
  game_init();
  loop();
  CloseWindow();
  return 0;
}
