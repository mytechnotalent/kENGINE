/**
 * @file game.c
 * @brief The Lesson 0xB8 demo window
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
#include "game.h"
#include "raylib.h"
#include "validate.h"
#include "weapon.h"
#include "weapon_def.h"

// Title shown at the top of the window.
#define TITLE "Add a Weapon"
// Key help shown at the bottom.
#define KEYS                                                                   \
  "Hold Space to fire  Tab next weapon  R read the file again  Esc quit"

// Content file, relative to the lesson folder.
#define CONTENT_PATH "assets/content.txt"
// Health of a fresh target.
#define TARGET_HP 100

// Weapons from the file, the one in hand and the target.
static weapon_def_t defs[CONTENT_MAX];
static int count;
static int held;
static weapon_t gun;
static int target;
static const char *status;

/**
 * @brief Take a weapon in hand with a full magazine
 *
 * @param index weapon index
 * @return none
 */
static void take(int index) {
  held = count > 0 ? index % count : 0;
  weapon_init(&gun, 6, 0.3f, 1.0f);
}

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
 * @brief Take the weapons from the content file
 *
 * @param none
 * @return none
 */
static void load(void) {
  content_table_t table;
  bool good = read_table(&table);
  count = good ? weapon_defs_from(&table, defs, CONTENT_MAX) : 0;
  target = TARGET_HP;
  take(0);
}

/**
 * @brief Fire at the target; a dead target is replaced
 *
 * @param none
 * @return none
 */
static void shoot(void) {
  if (count == 0 || !weapon_fire(&gun))
    return;
  target -= defs[held].damage;
  if (target <= 0)
    target = TARGET_HP;
}

/**
 * @brief Fire while Space is held, reload an empty magazine and run the timers
 *
 * @param none
 * @return none
 */
static void advance_gun(void) {
  if (IsKeyDown(KEY_SPACE))
    shoot();
  if (weapon_ammo(&gun) == 0)
    weapon_reload(&gun);
  weapon_update(&gun, GetFrameTime());
}

/**
 * @brief Read the keys and advance the weapon
 *
 * @param none
 * @return none
 */
static void update(void) {
  int key = GetKeyPressed();
  if (key == KEY_R)
    load();
  if (key == KEY_TAB)
    take(held + 1);
  advance_gun();
}

/**
 * @brief Draw one weapon, marked when it is in hand
 *
 * @param i weapon index
 * @return none
 */
static void draw_weapon(int i) {
  Color color = i == held ? MAROON : DARKGRAY;
  DrawText(TextFormat("%s  damage %d", defs[i].name, defs[i].damage), 40,
           90 + i * 30, 20, color);
}

/**
 * @brief Draw the target as a health bar
 *
 * @param none
 * @return none
 */
static void draw_target(void) {
  DrawRectangle(440, 100, 200, 24, LIGHTGRAY);
  DrawRectangle(440, 100, target * 200 / TARGET_HP, 24, MAROON);
  DrawText(TextFormat("target %d of %d", target, TARGET_HP), 440, 132, 20,
           DARKGRAY);
}

/**
 * @brief Draw the weapons, the target and the file status
 *
 * @param none
 * @return none
 */
static void draw_body(void) {
  for (int i = 0; i < count; ++i)
    draw_weapon(i);
  draw_target();
  DrawText(TextFormat("ammo %d of %d", weapon_ammo(&gun), gun.mag), 440, 170,
           20, DARKGRAY);
  DrawText(status, 40, 360, 20, count > 0 ? DARKGREEN : MAROON);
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0xB8");
  load();
  loop();
  CloseWindow();
  return 0;
}
