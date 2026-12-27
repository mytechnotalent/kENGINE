/**
 * @file game.c
 * @brief Running map fixtures and showing the results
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
#include "harness.h"
#include "raylib.h"

// Property list and layers of a small test map.
#define DEF(id, floor, ceil)                                                   \
  "{\"properties\": [{\"name\": \"id\", \"value\": " id "},"                   \
  "{\"name\": \"floor\", \"value\": " floor "},"                               \
  "{\"name\": \"ceil\", \"value\": " ceil "}]}"
#define START "{\"type\": \"player_start\", \"x\": 0, \"y\": 0}"
#define GRID(name, data) "{\"name\": \"" name "\", \"data\": [" data "]},"
#define OBJECTS(name, list) "{\"name\": \"" name "\", \"objects\": [" list "]}"
#define MAP(cells, defs, things)                                               \
  "{\"width\": 2, \"height\": 2, \"tilewidth\": 8,"                            \
  "\"properties\": [{\"name\": \"schema_version\", \"value\": 1}],"            \
  "\"layers\": [" GRID("sectors", cells) GRID("walls", cells)                  \
      GRID("floors", cells) GRID("ceilings", cells)                            \
          OBJECTS("sector_defs", defs) "," OBJECTS("things", things) "]}"

// A map that loads and validates.
static const char VALID[] = MAP("1, 1, 1, 1", DEF("1", "0", "3"), START);
// The same map with no things.
static const char NO_SPAWN[] = MAP("1, 1, 1, 1", DEF("1", "0", "3"), "");
// A map using sector 2 without defining it.
static const char UNDEFINED[] = MAP("2, 2, 2, 2", DEF("1", "0", "3"), START);
// A map with a walled-off open cell.
static const char UNREACHABLE[] = MAP("1, 0, 0, 1", DEF("1", "0", "3"), START);
// A map without its schema version.
static const char NO_VERSION[] =
    "{\"width\": 1, \"height\": 1, \"tilewidth\": 8, \"layers\": []}";
// The fixture table.
static const map_case_t CASES[] = {
    {"valid", VALID, OUTCOME_OK},
    {"no spawn", NO_SPAWN, OUTCOME_INVALID},
    {"undefined", UNDEFINED, OUTCOME_INVALID},
    {"unreachable", UNREACHABLE, OUTCOME_INVALID},
    {"no version", NO_VERSION, OUTCOME_INVALID},
    {"not json", "nope", OUTCOME_INVALID}};
// Number of cases.
#define CASE_COUNT (int)(sizeof(CASES) / sizeof(CASES[0]))

// Whether each case matched its expectation.
static bool OKS[CASE_MAX];

/**
 * @brief Evaluate every case once
 *
 * @param none
 * @return none
 */
static void evaluate(void) {
  for (int i = 0; i < CASE_COUNT; ++i)
    OKS[i] = map_outcome(CASES[i].json) == CASES[i].expect;
}

/**
 * @brief Draw one row per case
 *
 * @param none
 * @return none
 */
static void draw_rows(void) {
  for (int i = 0; i < CASE_COUNT; ++i)
    DrawText(TextFormat("%s  %s", OKS[i] ? "ok  " : "FAIL", CASES[i].name), 20,
             20 + i * 28, 20, OKS[i] ? DARKGREEN : MAROON);
}

/**
 * @brief Draw the counts and the hint
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  int passed = 0;
  for (int i = 0; i < CASE_COUNT; ++i)
    passed += OKS[i];
  DrawText(TextFormat("%d passed, %d failed", passed, CASE_COUNT - passed), 20,
           300, 20, DARKGRAY);
  DrawText("R: rerun  Esc quit", 20, 330, 16, GRAY);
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
  draw_rows();
  draw_hud();
  EndDrawing();
}

/**
 * @brief Rerun the cases on R
 *
 * @param none
 * @return none
 */
static void update(void) {
  if (IsKeyPressed(KEY_R))
    evaluate();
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x67: Map Tests");
  evaluate();
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
