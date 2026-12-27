/**
 * @file game.c
 * @brief Typing action sequences and seeing them match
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
#include "combo.h"
#include "raylib.h"

// Actions.
#define ACT_J 1
#define ACT_K 2
#define ACT_L 3

// The combo definitions.
static const combo_def_t DEFS[] = {{{ACT_J, ACT_K}, 2, "fireball"},
                                   {{ACT_K, ACT_L}, 2, "uppercut"},
                                   {{ACT_J, ACT_J, ACT_J}, 3, "triple"},
                                   {{ACT_L, ACT_K, ACT_J}, 3, "secret"}};
// Number of definitions.
#define DEF_N (int)(sizeof(DEFS) / sizeof(DEFS[0]))

// Recent actions.
static combo_state_t buf;
// The matching definition, -1 for none.
static int match = -1;

/**
 * @brief Push the pressed action keys
 *
 * @param none
 * @return none
 */
static void read_keys(void) {
  if (IsKeyPressed(KEY_J))
    combo_push(&buf, ACT_J);
  if (IsKeyPressed(KEY_K))
    combo_push(&buf, ACT_K);
  if (IsKeyPressed(KEY_L))
    combo_push(&buf, ACT_L);
}

/**
 * @brief Read the action keys and age the window
 *
 * @param none
 * @return none
 */
static void update(void) {
  combo_age(&buf, GetFrameTime());
  read_keys();
  match = combo_match(DEFS, DEF_N, &buf);
}

/**
 * @brief Draw the three action keys
 *
 * @param none
 * @return none
 */
static void draw_keys(void) {
  DrawRectangle(20, 60, 40, 40, LIGHTGRAY);
  DrawRectangle(70, 60, 40, 40, LIGHTGRAY);
  DrawRectangle(120, 60, 40, 40, LIGHTGRAY);
  DrawText("J", 34, 70, 20, DARKGRAY);
  DrawText("K", 84, 70, 20, DARKGRAY);
  DrawText("L", 134, 70, 20, DARKGRAY);
}

/**
 * @brief Draw one history entry
 *
 * @param i entry index
 * @return none
 */
static void draw_entry(int i) {
  int x = 20 + i * 60;
  DrawRectangle(x, 140, 50, 20, (Color){220, 220, 235, 255});
  DrawRectangle(x, 140, (int)(buf.left / COMBO_WINDOW * 50.0f), 20, MAROON);
  DrawText(TextFormat("%d", buf.history[i]), x + 20, 170, 16, DARKGRAY);
}

/**
 * @brief Draw the history with each press's remaining window
 *
 * @param none
 * @return none
 */
static void draw_history(void) {
  for (int i = 0; i < buf.count; ++i)
    draw_entry(i);
}

/**
 * @brief Draw the combo list, the matched one highlighted
 *
 * @param none
 * @return none
 */
static void draw_combos(void) {
  for (int i = 0; i < DEF_N; ++i)
    DrawText(TextFormat("%s (%d)", DEFS[i].name, DEFS[i].len), 20, 220 + i * 24,
             18, i == match ? MAROON : GRAY);
}

/**
 * @brief Draw the three panels
 *
 * @param none
 * @return none
 */
static void draw_panels(void) {
  draw_keys();
  draw_history();
  draw_combos();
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
  draw_panels();
  DrawText("Press J, K, L in sequence   Esc quit", 10, 10, 16, GRAY);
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x7B: Combos");
  combo_init(&buf);
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
