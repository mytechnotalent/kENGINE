/**
 * @file game.c
 * @brief Top-down viewer for the maps of the campaign
 * @author Kevin Thomas
 * @date December 26, 2026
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
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS
 * IN THE SOFTWARE.
 */

#include "game.h"
#include "campaign.h"
#include "defs.h"
#include "level.h"
#include "raylib.h"
#include <math.h>

// Window size.
#define WIDTH 1280
#define HEIGHT 720
// Space for the text above and below the plan.
#define TOP 64
#define BOTTOM 56
// Letters that mark a thing, from K_NONE to K_KEY_YELLOW.
#define LETTERS " ghiGbwB+ansrSCLRUY"

// Texts above the plan.
#define HEADLINE "%d. %s: %s"
#define FACTS "%d x %d cells, %d enemies, %d items, par %d s"

// Texts below the plan.
static const char *const LEGEND[2] = {
    "orange: enemy   green letter: item   green line: exit   "
    "brown line: door   red, blue, yellow: key and its door",
    "sky blue: lift   violet: secret   pink: teleporter      "
    "Left / Right: other level   Esc: quit"};
// Level on the screen.
static level_t level;
// Its place in the campaign, from 0.
static int number;

/**
 * @brief Load the level a few places further on, around the ends
 *
 * @param step places to move, 0 loads the current level again
 * @return false when the map cannot be read
 */
static bool show(int step) {
  number = (number + step + CAMPAIGN_COUNT) % CAMPAIGN_COUNT;
  return level_load(&level, CAMPAIGN[number].file);
}

/**
 * @brief Pixels per cell that let the whole plan fit
 *
 * @param none
 * @return size of one cell
 */
static float cell_size(void) {
  float w = (float)WIDTH / (float)level.map.width;
  float h = (float)(HEIGHT - TOP - BOTTOM) / (float)level.map.height;
  return floorf(fminf(w, h));
}

/**
 * @brief Place of a map point on the screen, with the plan centered
 *
 * @param x map position to the right
 * @param y map position downward
 * @return pixel position
 */
static Vector2 to_screen(float x, float y) {
  float left = ((float)WIDTH - (float)level.map.width * cell_size()) / 2.0f;
  return (Vector2){left + x * cell_size(), (float)TOP + y * cell_size()};
}

/**
 * @brief Color of an open cell: the higher the floor, the brighter
 *
 * @param floor floor height, -0.5 to 1.5
 * @return color
 */
static Color floor_color(float floor) {
  return ColorBrightness((Color){70, 74, 90, 255}, (floor + 0.2f) * 0.3f);
}

/**
 * @brief Draw one cell
 *
 * @param x column
 * @param y row
 * @return none
 */
static void draw_cell(int x, int y) {
  int id = level.map.cells[y * level.map.width + x];
  Color c =
      id == 0 ? (Color){18, 18, 22, 255} : floor_color(level.live[id].floor);
  float size = cell_size() - 1.0f;
  DrawRectangleV(to_screen((float)x, (float)y), (Vector2){size, size}, c);
}

/**
 * @brief Draw every cell
 *
 * @param none
 * @return none
 */
static void draw_cells(void) {
  for (int i = 0; i < level.map.width * level.map.height; ++i)
    draw_cell(i % level.map.width, i / level.map.width);
}

/**
 * @brief Draw one line in the color of its action
 *
 * @param l line
 * @return none
 */
static void draw_line(const linedef_t *l) {
  static const Color COLORS[] = {GRAY, BROWN,  SKYBLUE, GREEN,  RED,
                                 BLUE, YELLOW, VIOLET,  MAGENTA};
  Vector2 a = to_screen(l->a.x, l->a.y), b = to_screen(l->b.x, l->b.y);
  DrawLineEx(a, b, 4.0f, COLORS[l->special]);
}

/**
 * @brief Draw every line that does something
 *
 * @param none
 * @return none
 */
static void draw_lines(void) {
  for (int i = 0; i < level.map.line_count; ++i)
    draw_line(&level.map.lines[i]);
}

/**
 * @brief Color of a thing by its kind
 *
 * @param k kind
 * @return key color, orange for enemies, light green for other items
 */
static Color thing_color(kind_t k) {
  static const Color KEYS[3] = {RED, BLUE, YELLOW};
  if (k >= K_KEY_RED && k <= K_KEY_YELLOW)
    return KEYS[k - K_KEY_RED];
  return kind_is_enemy(k) ? ORANGE : LIME;
}

/**
 * @brief Draw one letter in the middle of a cell
 *
 * @param x column
 * @param y row
 * @param letter letter
 * @param c color
 * @return none
 */
static void draw_letter(int x, int y, char letter, Color c) {
  int size = (int)cell_size();
  const char *text = TextFormat("%c", letter);
  Vector2 at = to_screen((float)x + 0.5f, (float)y);
  DrawText(text, (int)at.x - MeasureText(text, size) / 2, (int)at.y, size, c);
}

/**
 * @brief Draw the letter of every thing, and a P where the player starts
 *
 * @param none
 * @return none
 */
static void draw_things(void) {
  for (int i = 0; i < level.map.thing_count; ++i) {
    const thing_t *t = &level.map.things[i];
    kind_t k = kind_find(t->type);
    draw_letter(t->x, t->y, LETTERS[k], thing_color(k));
  }
  draw_letter((int)level.map.spawn.x, (int)level.map.spawn.y, 'P', RAYWHITE);
}

/**
 * @brief Count the things that pass a test
 *
 * @param test kind_is_enemy or kind_is_item
 * @return number of things
 */
static int count(int (*test)(kind_t)) {
  int n = 0;
  for (int i = 0; i < level.map.thing_count; ++i)
    n += test(kind_find(level.map.things[i].type));
  return n;
}

/**
 * @brief Draw the name, the idea and the counts
 *
 * @param none
 * @return none
 */
static void draw_head(void) {
  const stage_t *s = &CAMPAIGN[number];
  int enemies = count(kind_is_enemy), items = count(kind_is_item);
  int w = level.map.width, h = level.map.height;
  DrawText(TextFormat(HEADLINE, number + 1, s->name, s->idea), 20, 8, 26, GOLD);
  DrawText(TextFormat(FACTS, w, h, enemies, items, s->par), 20, 38, 18,
           LIGHTGRAY);
}

/**
 * @brief Draw what the colors and keys mean
 *
 * @param none
 * @return none
 */
static void draw_legend(void) {
  DrawText(LEGEND[0], 20, HEIGHT - 48, 18, LIGHTGRAY);
  DrawText(LEGEND[1], 20, HEIGHT - 26, 18, LIGHTGRAY);
}

/**
 * @brief Draw one frame
 *
 * @param none
 * @return none
 */
static void draw(void) {
  BeginDrawing();
  ClearBackground(BLACK);
  draw_cells(), draw_lines(), draw_things();
  draw_head(), draw_legend();
  EndDrawing();
}

/**
 * @brief Change the level when an arrow key goes down
 *
 * @param none
 * @return false when a map cannot be read
 */
static bool update(void) {
  int step = IsKeyPressed(KEY_RIGHT) - IsKeyPressed(KEY_LEFT);
  return step == 0 || show(step);
}

int game_run(void) {
  InitWindow(WIDTH, HEIGHT, "kENGINE - plans"), SetTargetFPS(60);
  bool ok = show(0);
  while (ok && !WindowShouldClose())
    ok = update(), draw();
  CloseWindow();
  return ok ? 0 : 1;
}
