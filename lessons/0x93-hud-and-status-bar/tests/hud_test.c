/**
 * @file hud_test.c
 * @brief Tests for the HUD and the demo player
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

#include "hud.h"
#include "player.h"
#include <assert.h>

/**
 * @brief Whether two colors match on every channel
 *
 * @param a first
 * @param b second
 * @return true when equal
 */
static bool same(Color a, Color b) {
  return a.r == b.r && a.g == b.g && a.b == b.b && a.a == b.a;
}

/**
 * @brief Each step of the tint, including both boundaries
 *
 * @param none
 * @return none
 */
static void test_tint(void) {
  assert(hud_health_tint(100.0f) == 1.0f && hud_health_tint(50.1f) == 1.0f);
  assert(hud_health_tint(50.0f) == 0.7f && hud_health_tint(25.1f) == 0.7f);
  assert(hud_health_tint(25.0f) == 0.4f && hud_health_tint(0.0f) == 0.4f);
}

/**
 * @brief Shading scales red, green and blue and keeps alpha
 *
 * @param none
 * @return none
 */
static void test_shade(void) {
  Color c = {200, 100, 50, 255};
  assert(same(hud_shade(c, 1.0f), c));
  assert(same(hud_shade(c, 0.5f), (Color){100, 50, 25, 255}));
  assert(same(hud_shade(c, -1.0f), (Color){0, 0, 0, 255}));
}

/**
 * @brief A bar never leaves its frame
 *
 * @param none
 * @return none
 */
static void test_bar(void) {
  assert(hud_bar_width(100.0f, 100.0f) == HUD_W - 2 * HUD_PAD);
  assert(hud_bar_width(50.0f, 100.0f) == 116);
  assert(hud_bar_width(0.0f, 100.0f) == 0);
  assert(hud_bar_width(150.0f, 100.0f) == HUD_W - 2 * HUD_PAD);
  assert(hud_bar_width(-5.0f, 100.0f) == 0 && hud_bar_width(5, 0) == 0);
}

/**
 * @brief Health and armor stop at both ends
 *
 * @param none
 * @return none
 */
static void test_health(void) {
  player_t p;
  player_init(&p, (Vector2){0, 0});
  player_hurt(&p, 12.0f);
  assert(p.status.hp == 88.0f);
  player_hurt(&p, 500.0f), player_add_armor(&p, 500.0f);
  assert(p.status.hp == 0.0f && p.status.armor == 100.0f);
}

/**
 * @brief Healing stops at the cap
 *
 * @param none
 * @return none
 */
static void test_heal(void) {
  player_t p;
  player_init(&p, (Vector2){0, 0});
  player_hurt(&p, 12.0f), player_heal(&p, 10.0f);
  assert(p.status.hp == 98.0f);
  player_heal(&p, 10.0f);
  assert(p.status.hp == 100.0f);
}

/**
 * @brief 28 shells plus 5 is 30, not 33
 *
 * @param none
 * @return none
 */
static void test_ammo_cap(void) {
  player_t p;
  player_init(&p, (Vector2){0, 0});
  p.status.ammo = 28;
  player_add_ammo(&p, 5);
  assert(p.status.ammo == 30);
}

/**
 * @brief The player stops at the window edges
 *
 * @param none
 * @return none
 */
static void test_edges(void) {
  player_t p;
  player_init(&p, (Vector2){400, 225});
  player_move(&p, (Vector2){1, 1}, 100.0f);
  assert(p.pos.x == 788.0f && p.pos.y == 438.0f);
  player_move(&p, (Vector2){-1, -1}, 100.0f);
  assert(p.pos.x == 0.0f && p.pos.y == 0.0f);
}

int main(void) {
  test_tint(), test_shade(), test_bar();
  test_health(), test_heal(), test_ammo_cap(), test_edges();
  return 0;
}
