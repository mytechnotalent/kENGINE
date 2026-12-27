/**
 * @file game.c
 * @brief Lesson 0xA7: every asset of the pipeline on one screen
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
#include "pipeline.h"
#include "raylib.h"

// Everything the code knows about the art.
static pipeline_t p;
// One texture per asset; the palette has none.
static Texture2D tex[ART_COUNT];
// Assets that passed their check, and the seconds since the start.
static int passed;
static float seconds;

/**
 * @brief Animate, fire and follow the mouse
 *
 * @param none
 * @return none
 */
static void update(void) {
  seconds += GetFrameTime();
  weapon_update(&p.weapon, GetFrameTime());
  if (IsKeyPressed(KEY_SPACE))
    weapon_fire(&p.weapon);
  cursor_move(&p.cursor, GetMouseX(), GetMouseY());
  cursor_clamp(&p.cursor, SCREEN_W, SCREEN_H);
}

/**
 * @brief Draw all 64 swatches in two rows
 *
 * @param none
 * @return none
 */
static void draw_palette(void) {
  for (int i = 0; i < palette_count(&p.palette); ++i)
    DrawRectangle(20 + (i % 32) * 16, 60 + (i / 32) * 16, 15, 15,
                  palette_color(&p.palette, i));
}

/**
 * @brief Draw the eight tiles at half size
 *
 * @param none
 * @return none
 */
static void draw_tiles(void) {
  for (int id = 1; id <= 8; ++id) {
    Rectangle to = {20.0f + (float)((id - 1) % 4) * 66,
                    110.0f + (float)((id - 1) / 4) * 66, 64, 64};
    DrawTexturePro(tex[ART_TILES], tile_rect(&p.tiles, id), to, (Vector2){0, 0},
                   0.0f, WHITE);
  }
}

/**
 * @brief Draw the imp walking
 *
 * @param none
 * @return none
 */
static void draw_enemy(void) {
  int frame = sheet_frame(&p.sheet, sheet_find(&p.sheet, "walk"), seconds);
  DrawTextureRec(tex[ART_ENEMY], sheet_rect(&p.sheet, frame),
                 (Vector2){500, 100}, WHITE);
}

/**
 * @brief Draw the shotgun at the bottom center
 *
 * @param none
 * @return none
 */
static void draw_weapon(void) {
  float x = (float)(weapon_frame(&p.weapon) * WEAPON_W);
  DrawTextureRec(
      tex[ART_WEAPON], (Rectangle){x, 0, WEAPON_W, WEAPON_H_PX},
      (Vector2){(SCREEN_W - WEAPON_W) / 2.0f, SCREEN_H - WEAPON_H_PX}, WHITE);
}

/**
 * @brief Draw a HUD icon
 *
 * @param icon icon number
 * @param r its region
 * @return none
 */
static void draw_icon(int icon, const hud_rect_t *r) {
  hud_rect_t to = hud_icon(r);
  Rectangle from = {(float)(icon * HUD_ICON), 0, HUD_ICON, HUD_ICON};
  DrawTextureRec(tex[ART_HUD], from, (Vector2){(float)to.x, (float)to.y},
                 WHITE);
  DrawRectangleLines(r->x, r->y, r->w, r->h, LIGHTGRAY);
}

/**
 * @brief Draw the HUD icons and the application icon
 *
 * @param none
 * @return none
 */
static void draw_ui(void) {
  draw_icon(0, &p.hud.health);
  draw_icon(1, &p.hud.armor);
  draw_icon(2, &p.hud.ammo);
  draw_icon(3, &p.hud.score);
  DrawTexture(tex[ART_ICON], 20, 260, WHITE);
}

/**
 * @brief Draw the cursor
 *
 * @param none
 * @return none
 */
static void draw_cursor(void) {
  int x = cursor_left(&p.cursor), y = cursor_top(&p.cursor);
  DrawTexture(tex[ART_CURSOR], x, y, WHITE);
}

/**
 * @brief Draw every asset, the cursor last
 *
 * @param none
 * @return none
 */
static void draw_art(void) {
  draw_palette();
  draw_tiles();
  draw_enemy();
  draw_weapon();
  draw_ui();
  draw_cursor();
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
  DrawText(TextFormat("Art pipeline: %d of %d checks pass", passed, ART_COUNT),
           20, 20, 24, passed == ART_COUNT ? DARKGREEN : RED);
  draw_art();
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
 * @brief Check the files and load the textures
 *
 * @param none
 * @return none
 */
static void setup(void) {
  pipeline_init(&p);
  passed = pipeline_count(&p);
  for (int a = ART_TILES; a < ART_COUNT; ++a)
    tex[a] = LoadTexture(pipeline_path((art_t)a));
  SetWindowIcon(icon_image(&p.icon));
  HideCursor(), SetTargetFPS(60);
}

/**
 * @brief Unload the textures
 *
 * @param none
 * @return none
 */
static void teardown(void) {
  for (int a = ART_TILES; a < ART_COUNT; ++a)
    UnloadTexture(tex[a]);
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0xA7: Art Pipeline");
  setup();
  loop();
  teardown();
  CloseWindow();
  return 0;
}
