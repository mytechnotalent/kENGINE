/**
 * @file hud.c
 * @brief The HUD: status bar, crosshair and low-health tint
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
#include "raymath.h"

int hud_bar_width(float value, float full) {
  float frac = full > 0.0f ? Clamp(value / full, 0.0f, 1.0f) : 0.0f;
  return (int)((HUD_W - 2 * HUD_PAD) * frac);
}

/**
 * @brief Draw one bar with its label on top
 *
 * @param label text
 * @param value current value
 * @param x bar left
 * @param y bar top
 * @param c bar color
 * @return none
 */
static void bar(const char *label, float value, int x, int y, Color c) {
  DrawRectangle(x, y, hud_bar_width(value, HUD_FULL), 16, c);
  DrawText(label, x + 4, y + 2, 14, RAYWHITE);
}

/**
 * @brief Draw the ammo line
 *
 * @param s status
 * @param x left
 * @param y top
 * @return none
 */
static void draw_ammo(const status_t *s, int x, int y) {
  DrawText(TextFormat("ammo %d / %d", s->ammo, s->ammo_max), x + 4, y, 16,
           RAYWHITE);
}

void hud_status(const status_t *s, int x, int y) {
  DrawRectangle(x, y, HUD_W, HUD_HH, Fade(BLACK, 0.5f));
  DrawRectangleLines(x, y, HUD_W, HUD_HH, LIGHTGRAY);
  bar("HP", s->hp, x + HUD_PAD, y + 4, MAROON);
  bar("AR", s->armor, x + HUD_PAD, y + 24, DARKBLUE);
  draw_ammo(s, x + HUD_PAD, y + 46);
}

/**
 * @brief Draw one arm of the crosshair
 *
 * @param c crosshair
 * @param center middle of the screen
 * @param dir unit direction of the arm
 * @return none
 */
static void arm(const crosshair_t *c, Vector2 center, Vector2 dir) {
  Vector2 a = Vector2Add(center, Vector2Scale(dir, c->gap));
  Vector2 b = Vector2Add(center, Vector2Scale(dir, c->gap + c->size));
  DrawLineEx(a, b, c->thick, RED);
}

void hud_crosshair(const crosshair_t *c, int cx, int cy) {
  Vector2 center = {(float)cx, (float)cy};
  arm(c, center, (Vector2){-1, 0});
  arm(c, center, (Vector2){1, 0});
  arm(c, center, (Vector2){0, -1});
  arm(c, center, (Vector2){0, 1});
  DrawCircle(cx, cy, 1.5f, RED);
}

float hud_health_tint(float hp) {
  if (hp <= 25.0f)
    return 0.4f;
  if (hp <= 50.0f)
    return 0.7f;
  return 1.0f;
}

Color hud_shade(Color c, float k) {
  k = Clamp(k, 0.0f, 1.0f);
  return (Color){(unsigned char)(c.r * k), (unsigned char)(c.g * k),
                 (unsigned char)(c.b * k), c.a};
}
