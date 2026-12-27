/**
 * @file pipeline.h
 * @brief Header for the art pipeline: metadata and checks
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

#ifndef PIPELINE_H
#define PIPELINE_H

#include "cursor.h"
#include "hud.h"
#include "icon.h"
#include "palette.h"
#include "sheet.h"
#include "tileset.h"
#include "weapon.h"

// Weapon frame size.
#define WEAPON_W 512
#define WEAPON_H_PX 256

/**
 * @brief The art of the game; the order is the order of lessons 0xA0 to 0xA6
 */
typedef enum {
  ART_PALETTE, // kengine.gpl
  ART_TILES,   // tiles.png
  ART_ENEMY,   // imp.png
  ART_WEAPON,  // shotgun.png
  ART_HUD,     // hud.png
  ART_ICON,    // icon.png
  ART_CURSOR,  // cursor.png
  ART_COUNT,   // Number of assets.
} art_t;

/**
 * @brief Everything the code knows about the art
 */
typedef struct {
  palette_t palette; // Shared palette.
  tileset_t tiles;   // Tile slicing.
  sheet_t sheet;     // Enemy sheet.
  weapon_t weapon;   // Weapon state.
  hud_layout_t hud;  // HUD layout.
  icon_t icon;       // App icon.
  cursor_t cursor;   // Mouse cursor.
} pipeline_t;

/**
 * @brief Fill in the metadata of every asset and load the icon
 *
 * @param p pipeline
 * @return none
 */
void pipeline_init(pipeline_t *p);

/**
 * @brief File of an asset
 *
 * @param a asset
 * @return path, or "" when out of range
 */
const char *pipeline_path(art_t a);

/**
 * @brief Image size that the metadata promises
 *
 * @param p pipeline
 * @param a asset
 * @param w receives the width
 * @param h receives the height
 * @return none
 */
void pipeline_size(const pipeline_t *p, art_t a, int *w, int *h);

/**
 * @brief Whether an image file has a size and uses palette colors only
 *
 * @param p pipeline
 * @param path image file
 * @param w expected width
 * @param h expected height
 * @return true when all of it is right
 */
bool pipeline_image_ok(const pipeline_t *p, const char *path, int w, int h);

/**
 * @brief Whether an asset passes its check
 *
 * @param p pipeline
 * @param a asset
 * @return true when the file matches the code
 */
bool pipeline_ok(const pipeline_t *p, art_t a);

/**
 * @brief Count the assets that pass
 *
 * @param p pipeline
 * @return 0 to ART_COUNT
 */
int pipeline_count(const pipeline_t *p);

#endif // PIPELINE_H
