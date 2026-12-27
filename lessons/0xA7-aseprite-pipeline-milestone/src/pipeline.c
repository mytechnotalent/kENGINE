/**
 * @file pipeline.c
 * @brief The art pipeline: metadata, and checks against the files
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

#include "pipeline.h"
#include <stdio.h>

// Tiles in the tileset.
#define TILES 8
// Icons in the HUD strip.
#define HUD_ICONS 4

/**
 * @brief Metadata of tiles, enemy and weapon
 *
 * @param p pipeline
 * @return none
 */
static void init_art(pipeline_t *p) {
  palette_init(&p->palette);
  p->tiles = (tileset_t){4, 128, 128, 2, 1};
  sheet_init(&p->sheet, 256, 256, 4, 8);
  sheet_add_tag(&p->sheet, "idle", 0, 4, 5.0f, true);
  sheet_add_tag(&p->sheet, "walk", 4, 4, 8.0f, true);
  weapon_init(&p->weapon, 4, 2.0f);
}

/**
 * @brief Metadata of HUD, icon and cursor
 *
 * @param p pipeline
 * @return none
 */
static void init_ui(pipeline_t *p) {
  hud_layout_init(&p->hud, 800, 450);
  icon_init(&p->icon, ICON_MAX, ICON_MAX);
  icon_load(&p->icon, pipeline_path(ART_ICON));
  cursor_init(&p->cursor, 32, 32, 2, 2);
}

void pipeline_init(pipeline_t *p) {
  init_art(p);
  init_ui(p);
}

const char *pipeline_path(art_t a) {
  static const char *const PATHS[ART_COUNT] = {
      "assets/kengine.gpl", "assets/tiles.png", "assets/imp.png",
      "assets/shotgun.png", "assets/hud.png",   "assets/icon.png",
      "assets/cursor.png"};
  return (int)a >= 0 && a < ART_COUNT ? PATHS[a] : "";
}

/**
 * @brief Size of the tileset image: last tile plus margin
 *
 * @param t tileset
 * @param w receives the width
 * @param h receives the height
 * @return none
 */
static void tiles_size(const tileset_t *t, int *w, int *h) {
  Rectangle last = tile_rect(t, TILES);
  *w = (int)(last.x + last.width) + t->margin;
  *h = (int)(last.y + last.height) + t->margin;
}

/**
 * @brief Size of the enemy image: columns times rows
 *
 * @param s sheet
 * @param w receives the width
 * @param h receives the height
 * @return none
 */
static void sheet_size(const sheet_t *s, int *w, int *h) {
  *w = s->columns * s->frame_w;
  *h = (s->count + s->columns - 1) / s->columns * s->frame_h;
}

/**
 * @brief Size of the weapon and HUD strips, which are one row each
 *
 * @param p pipeline
 * @param a asset
 * @param w receives the width
 * @param h receives the height
 * @return none
 */
static void strip_size(const pipeline_t *p, art_t a, int *w, int *h) {
  if (a == ART_WEAPON)
    *w = p->weapon.frame_count * WEAPON_W, *h = WEAPON_H_PX;
  if (a == ART_HUD)
    *w = HUD_ICONS * HUD_ICON, *h = HUD_ICON;
}

/**
 * @brief Size of the icon and the cursor, which are one picture each
 *
 * @param p pipeline
 * @param a asset
 * @param w receives the width
 * @param h receives the height
 * @return none
 */
static void single_size(const pipeline_t *p, art_t a, int *w, int *h) {
  if (a == ART_ICON)
    *w = *h = ICON_MAX;
  if (a == ART_CURSOR)
    *w = p->cursor.w, *h = p->cursor.h;
}

void pipeline_size(const pipeline_t *p, art_t a, int *w, int *h) {
  *w = *h = 0;
  if (a == ART_TILES)
    tiles_size(&p->tiles, w, h);
  if (a == ART_ENEMY)
    sheet_size(&p->sheet, w, h);
  strip_size(p, a, w, h), single_size(p, a, w, h);
}

/**
 * @brief Whether a pixel may be there
 *
 * @param p palette
 * @param c pixel color
 * @return true for see-through pixels and palette colors
 */
static bool color_ok(const palette_t *p, Color c) {
  return c.a == 0 || palette_find(p, c) >= 0;
}

/**
 * @brief Whether every pixel is a palette color
 *
 * @param p palette
 * @param img image
 * @return true when none is foreign
 */
static bool colors_ok(const palette_t *p, Image img) {
  for (int y = 0; y < img.height; ++y)
    for (int x = 0; x < img.width; ++x)
      if (!color_ok(p, GetImageColor(img, x, y)))
        return false;
  return true;
}

bool pipeline_image_ok(const pipeline_t *p, const char *path, int w, int h) {
  Image img = LoadImage(path);
  bool ok = img.data && img.width == w && img.height == h &&
            colors_ok(&p->palette, img);
  UnloadImage(img);
  return ok;
}

/**
 * @brief Whether a line of a palette file matches an entry
 *
 * @param f file at the line
 * @param c expected color
 * @return true when red, green and blue agree
 */
static bool line_ok(FILE *f, Color c) {
  int r, g, b;
  return fscanf(f, "%d %d %d %*d", &r, &g, &b) == 3 && r == c.r && g == c.g &&
         b == c.b;
}

/**
 * @brief Whether an open palette file holds the entries of the code
 *
 * @param p palette
 * @param f open file
 * @return true when all agree
 */
static bool entries_ok(const palette_t *p, FILE *f) {
  bool ok = fscanf(f, "GIMP Palette Name: kENGINE Columns: 16 #") == 0;
  for (int i = 0; ok && i < palette_count(p); ++i)
    ok = line_ok(f, palette_color(p, i));
  return ok;
}

/**
 * @brief Whether a palette file agrees with the code
 *
 * @param p palette
 * @param path GPL file
 * @return true when it does
 */
static bool gpl_ok(const palette_t *p, const char *path) {
  FILE *f = fopen(path, "r");
  if (!f)
    return false;
  bool ok = entries_ok(p, f);
  fclose(f);
  return ok;
}

bool pipeline_ok(const pipeline_t *p, art_t a) {
  int w, h;
  if (a == ART_PALETTE)
    return gpl_ok(&p->palette, pipeline_path(a));
  pipeline_size(p, a, &w, &h);
  return pipeline_image_ok(p, pipeline_path(a), w, h);
}

int pipeline_count(const pipeline_t *p) {
  int n = 0;
  for (int a = 0; a < ART_COUNT; ++a)
    n += pipeline_ok(p, (art_t)a);
  return n;
}
