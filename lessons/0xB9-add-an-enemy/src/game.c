/**
 * @file game.c
 * @brief The Lesson 0xB9 demo window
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

#include "content.h"
#include "content_load.h"
#include "enemy_def.h"
#include "game.h"
#include "raylib.h"
#include "validate.h"

// Title shown at the top of the window.
#define TITLE "Add an Enemy"
// Key help shown at the bottom.
#define KEYS                                                                   \
  "1-9 spawn  Space hit everyone for 10  R read the file again  Esc quit"

// Content file, relative to the lesson folder.
#define CONTENT_PATH "assets/content.txt"
// Most enemies on the field.
#define FIELD_MAX 12

/**
 * @brief One spawned enemy
 */
typedef struct {
  int def; // Index of its definition.
  int hp;  // Hit points left.
} enemy_t;

// Definitions from the file and the enemies on the field.
static enemy_def_t defs[CONTENT_MAX];
static int count;
static enemy_t field[FIELD_MAX];
static int alive;
static const char *status;

/**
 * @brief Read the content file into a table
 *
 * @param table receives the rows
 * @return true when the file is good
 */
static bool read_table(content_table_t *table) {
  load_report_t report;
  bool good = content_load_file(table, CONTENT_PATH, &report);
  status = good ? content_validate(table).error : "bad or missing file";
  return good;
}

/**
 * @brief Take the enemies from the content file and clear the field
 *
 * @param none
 * @return none
 */
static void load(void) {
  content_table_t table;
  bool good = read_table(&table);
  count = good ? enemy_defs_from(&table, defs, CONTENT_MAX) : 0;
  alive = 0;
}

/**
 * @brief Put one enemy on the field with the hit points from the file
 *
 * @param def definition index; any other number is ignored
 * @return none
 */
static void spawn(int def) {
  if (def >= 0 && def < count && alive < FIELD_MAX)
    field[alive++] = (enemy_t){def, defs[def].hp};
}

/**
 * @brief Hurt everyone and drop the dead
 *
 * @param damage hit points to remove
 * @return none
 */
static void hit_all(int damage) {
  int kept = 0;
  for (int i = 0; i < alive; ++i)
    if (field[i].hp > damage)
      field[kept++] = (enemy_t){field[i].def, field[i].hp - damage};
  alive = kept;
}

/**
 * @brief Read the keys
 *
 * @param none
 * @return none
 */
static void update(void) {
  if (IsKeyPressed(KEY_SPACE))
    hit_all(10);
  if (IsKeyPressed(KEY_R))
    load();
  spawn(GetKeyPressed() - KEY_ONE);
}

/**
 * @brief Draw one spawned enemy with its health bar
 *
 * @param i field index
 * @return none
 */
static void draw_enemy(int i) {
  const enemy_def_t *d = &defs[field[i].def];
  int x = 40 + i % 6 * 110, y = 190 + i / 6 * 90;
  DrawRectangle(x, y, 90, 40, Fade(MAROON, 0.4f));
  DrawRectangle(x, y + 44, field[i].hp * 90 / d->hp, 6, DARKGREEN);
  DrawText(TextFormat("%s %d", d->name, field[i].hp), x + 4, y + 12, 16,
           DARKGRAY);
}

/**
 * @brief Draw the definitions, the field and the file status
 *
 * @param none
 * @return none
 */
static void draw_body(void) {
  for (int i = 0; i < count; ++i)
    DrawText(TextFormat("%d  %s  hp %d", i + 1, defs[i].name, defs[i].hp), 40,
             80 + i * 26, 20, DARKGRAY);
  for (int i = 0; i < alive; ++i)
    draw_enemy(i);
  DrawText(status, 40, 384, 20, count > 0 ? DARKGREEN : MAROON);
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
  DrawText(TITLE, 40, 24, 36, MAROON);
  draw_body();
  DrawText(KEYS, 40, 416, 16, GRAY);
  EndDrawing();
}

/**
 * @brief Run the game loop until the window closes
 *
 * @param none
 * @return none
 */
static void loop(void) {
  SetTargetFPS(60);
  while (!WindowShouldClose()) {
    update();
    draw();
  }
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0xB9");
  load();
  loop();
  CloseWindow();
  return 0;
}
