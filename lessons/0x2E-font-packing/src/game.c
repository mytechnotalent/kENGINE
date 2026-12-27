/**
 * @file game.c
 * @brief Watching glyphs fill an atlas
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
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS
 * IN THE SOFTWARE.
 */

#include "game.h"
#include "atlas.h"
#include "packer.h"
#include "raylib.h"

// Practice atlas size in pixels.
#define PRACTICE 256
// Rectangles to attempt.
#define GLYPHS 80
// Gap between rectangles.
#define GAP 2
// Left edge of the font panel.
#define FONT_X 440
// Text drawn from our own atlas.
#define SAMPLE "Drawn from our own atlas!"

// The practice packer.
static packer_t packer;
// The real font, packed by us.
static atlas_t font;

/**
 * @brief Color for one rectangle id
 *
 * @param id rectangle id
 * @return fill color
 */
static Color color_for(int id) {
  return (Color){(unsigned char)(id * 37), (unsigned char)(id * 17 + 80),
                 (unsigned char)(id * 53 + 120), 255};
}

/**
 * @brief Repack a fresh set of random rectangles
 *
 * @param none
 * @return none
 */
static void build(void) {
  packer_init(&packer, PRACTICE, PRACTICE);
  for (int i = 0; i < GLYPHS; ++i)
    packer_add(&packer, i, GetRandomValue(6, 24), GetRandomValue(6, 24), GAP);
}

/**
 * @brief Draw the practice atlas
 *
 * @param none
 * @return none
 */
static void draw_atlas(void) {
  DrawRectangleLines(40, 60, PRACTICE, PRACTICE, DARKGRAY);
  for (int i = 0; i < packer.count; ++i) {
    packed_t *g = &packer.items[i];
    DrawRectangle(40 + g->x, 60 + g->y, g->w, g->h, color_for(g->id));
  }
}

/**
 * @brief Draw our font atlas at twice its size
 *
 * @param none
 * @return none
 */
static void draw_font(void) {
  Rectangle box = {FONT_X, 60, ATLAS_SIZE * 2, ATLAS_SIZE * 2};
  DrawRectangleRec(box, DARKBLUE);
  DrawTextureEx(font.texture, (Vector2){box.x, box.y}, 0.0f, 2.0f, WHITE);
  DrawText(TextFormat("font atlas: %d glyphs", font.packer.count), FONT_X, 30,
           16, DARKGRAY);
}

/**
 * @brief Draw one line of text with our own atlas
 *
 * @param none
 * @return none
 */
static void draw_sample(void) {
  Vector2 pen = {40, 370};
  atlas_text(&font, SAMPLE, (int)sizeof(SAMPLE) - 1, pen, 3.0f, MAROON);
}

/**
 * @brief Draw the statistics and the hint
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(
      TextFormat("practice: %d   used %d of %d (%.0f%%)", packer.count,
                 packer_used(&packer), PRACTICE * PRACTICE,
                 100.0f * (float)packer_used(&packer) / (PRACTICE * PRACTICE)),
      40, 30, 16, DARKGRAY);
  DrawText("R: repack   Esc: quit", 40, 330, 16, GRAY);
}

/**
 * @brief Read the repack key
 *
 * @param none
 * @return none
 */
static void update(void) {
  if (IsKeyPressed(KEY_R))
    build();
}

/**
 * @brief Draw both atlases, the sample line and the text
 *
 * @param none
 * @return none
 */
static void draw_panels(void) {
  draw_atlas();
  draw_font();
  draw_sample();
  draw_hud();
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
 * @brief Pack raylib's built-in font into our atlas
 *
 * @param none
 * @return true when every glyph fits
 */
static bool load_font(void) {
  Font source = GetFontDefault();
  if (!atlas_build(&font, source.glyphs, source.glyphCount))
    return false;
  atlas_upload(&font);
  return true;
}

/**
 * @brief Pack both atlases and run until the window closes
 *
 * @param none
 * @return 0 on success, 1 when the font does not fit
 */
static int play(void) {
  build();
  bool ok = load_font();
  if (ok)
    loop();
  atlas_free(&font);
  return ok ? 0 : 1;
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x2E: Font Packing");
  SetTargetFPS(60);
  int code = play();
  CloseWindow();
  return code;
}
