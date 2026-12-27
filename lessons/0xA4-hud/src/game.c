/**
 * @file game.c
 * @brief Lesson 0xA4: a HUD with real icons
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
#include "hud.h"
#include "raylib.h"

// Icons in assets/hud.png, from left to right.
enum { ICON_HEART, ICON_SHIELD, ICON_SHELL, ICON_STAR };

// The layout.
static hud_layout_t h;
// The icon strip.
static Texture2D tex;
// Whether the regions are outlined.
static bool outlines;

/**
 * @brief Turn the outlines on or off
 *
 * @param none
 * @return none
 */
static void update(void) {
  if (IsKeyPressed(KEY_TAB))
    outlines = !outlines;
}

/**
 * @brief Draw an icon next to its region
 *
 * @param icon icon number
 * @param r region
 * @return none
 */
static void draw_icon(int icon, const hud_rect_t *r) {
  hud_rect_t to = hud_icon(r);
  Rectangle from = {(float)(icon * HUD_ICON), 0, HUD_ICON, HUD_ICON};
  DrawTextureRec(tex, from, (Vector2){(float)to.x, (float)to.y}, WHITE);
}

/**
 * @brief Draw a bar
 *
 * @param icon icon number
 * @param r region
 * @param value 0 to 100
 * @param c color
 * @return none
 */
static void draw_bar(int icon, const hud_rect_t *r, int value, Color c) {
  draw_icon(icon, r);
  DrawRectangle(r->x, r->y, r->w, r->h, LIGHTGRAY);
  DrawRectangle(r->x, r->y, r->w * value / 100, r->h, c);
}

/**
 * @brief Draw a number
 *
 * @param icon icon number
 * @param r region
 * @param value number
 * @return none
 */
static void draw_number(int icon, const hud_rect_t *r, int value) {
  draw_icon(icon, r);
  DrawText(TextFormat("%d", value), r->x, r->y + 4, 24, DARKGRAY);
}

/**
 * @brief Outline a region and its icon
 *
 * @param r region
 * @return none
 */
static void draw_outline(const hud_rect_t *r) {
  hud_rect_t i = hud_icon(r);
  DrawRectangleLines(r->x, r->y, r->w, r->h, MAGENTA);
  DrawRectangleLines(i.x, i.y, i.w, i.h, MAGENTA);
}

/**
 * @brief Outline all four regions
 *
 * @param none
 * @return none
 */
static void draw_outlines(void) {
  draw_outline(&h.health);
  draw_outline(&h.armor);
  draw_outline(&h.ammo);
  draw_outline(&h.score);
}

/**
 * @brief Draw the HUD with sample values
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  draw_bar(ICON_HEART, &h.health, 75, MAROON);
  draw_bar(ICON_SHIELD, &h.armor, 40, DARKBLUE);
  draw_number(ICON_SHELL, &h.ammo, 24);
  draw_number(ICON_STAR, &h.score, 1250);
  if (outlines)
    draw_outlines();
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
  DrawText("HUD Layout", 280, 40, 36, MAROON);
  DrawText("Tab outlines   Esc quit", 300, 200, 16, GRAY);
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

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0xA4: HUD");
  tex = LoadTexture("assets/hud.png");
  hud_layout_init(&h, SCREEN_W, SCREEN_H), SetTargetFPS(60);
  loop();
  UnloadTexture(tex), CloseWindow();
  return 0;
}
