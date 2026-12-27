/**
 * @file scene.c
 * @brief Draw a run with the HUD from 0x93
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

#include "scene.h"
#include "hud.h"

// Half the side of a pickup square in pixels.
#define ITEM_HALF 8

/**
 * @brief Draw one pickup as a square
 *
 * @param p center
 * @param c color
 * @return none
 */
static void draw_item(Vector2 p, Color c) {
  DrawRectangle((int)p.x - ITEM_HALF, (int)p.y - ITEM_HALF, 2 * ITEM_HALF,
                2 * ITEM_HALF, c);
}

/**
 * @brief Draw the pickups that are left
 *
 * @param g state
 * @return none
 */
static void draw_items(const gamestate_t *g) {
  static const Color COLORS[ITEMS] = {MAROON, DARKBLUE, GOLD};
  for (int i = 0; i < ITEMS; ++i)
    if (!g->item_taken[i])
      draw_item(g->items[i], COLORS[i]);
}

/**
 * @brief Draw one enemy, red when one more shell kills it
 *
 * @param e enemy
 * @return none
 */
static void draw_enemy(const typed_t *e) {
  if (!typed_dead(e))
    DrawCircleV(e->pos, 12.0f, e->hp <= 25.0f ? RED : e->stats.color);
}

/**
 * @brief Draw the boss: gray asleep, maroon awake, ringed before an attack
 *
 * @param g state
 * @return none
 */
static void draw_boss(const gamestate_t *g) {
  if (boss_dead(&g->boss))
    return;
  DrawCircleV(g->boss.pos, 24.0f, g->boss_awake ? MAROON : GRAY);
  if (g->boss_awake && boss_telegraph(&g->boss))
    DrawCircleLines((int)g->boss.pos.x, (int)g->boss.pos.y, 30.0f, ORANGE);
}

/**
 * @brief Draw the score, the lives and the difficulty
 *
 * @param g state
 * @return none
 */
static void draw_score(const gamestate_t *g) {
  const char *level = diff_name(diff_level(&g->diff));
  DrawText(TextFormat("score %d   lives %d   %s", g->score,
                      life_count(&g->life), level),
           10, 10, 16, MAROON);
}

/**
 * @brief Draw the status bar and the score line
 *
 * @param g state
 * @return none
 */
static void draw_hud(const gamestate_t *g) {
  status_t s = {g->health.hp, g->health.armor, g->ammo, AMMO_MAX};
  hud_status(&s, 10, (int)WORLD_H - HUD_HH - 10);
  draw_score(g);
}

/**
 * @brief Draw every actor
 *
 * @param g state
 * @return none
 */
static void draw_actors(const gamestate_t *g) {
  for (int i = 0; i < ENEMIES; ++i)
    draw_enemy(&g->enemies[i]);
  draw_boss(g);
  DrawRectangle((int)g->player.x - 6, (int)g->player.y - 6, 12, 12, DARKBLUE);
}

void scene_draw(const gamestate_t *g) {
  ClearBackground(hud_shade(RAYWHITE, hud_health_tint(g->health.hp)));
  draw_items(g);
  draw_actors(g);
  draw_hud(g);
}
