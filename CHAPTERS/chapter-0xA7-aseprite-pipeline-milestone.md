# Lesson 0xA7 - Aseprite Pipeline Milestone

> **Before you start:** [Lesson 0xA6 - Cursor](chapter-0xA6-cursor.md)
>
> **Goal:** the complete art pipeline: one palette, six pictures, and a program that checks every file. Size wrong, color not in the palette, file missing: the check finds it before a player does.
>
> **Files:** [`lessons/0xA7-aseprite-pipeline-milestone/`](../lessons/0xA7-aseprite-pipeline-milestone/)

Controls: `Space` fire, move the mouse, `Esc` quit.

By the end you will be able to explain what a pipeline is, how the expected size of a picture follows from its metadata, how a program checks every pixel against the palette, and why a count must be computed and not written down.

## What you need

- Lessons `0xA0` through `0xA6` finished
- `clang-format` for the format check

## From the drawing to the game

A **pipeline** is the way of a thing through several stations, always in the same order:

```
kengine.gpl      imp.lua         imp.aseprite         imp.png          texture
 palette   -->   script   -->    drawing with   -->   sheet the  -->   on the
 (0xA0)                          frames and tags      game loads       graphics card
```

`make art` runs the first four stations for all pictures. At the end of a factory line somebody checks the goods. That is the new part of this lesson.

## Seven assets

| Asset | File | Size | From the numbers |
| --- | --- | --- | --- |
| palette | `kengine.gpl` | 64 lines | `palette_init` |
| tiles | `tiles.png` | 519 x 261 | last tile plus margin |
| enemy | `imp.png` | 1024 x 512 | 4 columns, 2 rows of 256 |
| weapon | `shotgun.png` | 2048 x 256 | 4 frames of 512 |
| HUD | `hud.png` | 128 x 32 | 4 icons of 32 |
| icon | `icon.png` | 64 x 64 | `ICON_MAX` |
| cursor | `cursor.png` | 32 x 32 | size in `cursor_init` |

The sizes in the fourth column are nowhere in the code. They are computed from the **metadata**, the numbers with which the game cuts the picture:

```c
*w = s->columns * s->frame_w;
*h = (s->count + s->columns - 1) / s->columns * s->frame_h;
```

The second line counts rows and rounds up. 8 frames in 4 columns: `(8 + 3) / 4 = 2` rows. With 9 frames: `(9 + 3) / 4 = 3`. Without the `+ columns - 1`, the ninth frame would have no row.

If somebody exports the imp with 8 columns, the picture is 2048 x 256. It looks fine in every viewer, and the game would show air. The check says no.

## Every pixel in the palette

```c
static bool color_ok(const palette_t *p, Color c) {
  return c.a == 0 || palette_find(p, c) >= 0;
}
```

A see-through pixel is always fine. Any other must be one of the 63 solid colors exactly. The test makes a black picture with one single pixel of (254, 255, 255), almost white. No eye sees it, and the check refuses it. Such pixels come from a soft brush, from scaling, or from a picture that was copied in from elsewhere.

## A count that means something

An earlier version of this lesson had a function `pipeline_count` with one line: `return 7;`. It was right on the day it was written, and it would have said 7 with an empty `assets` folder. Now it looks:

```c
int pipeline_count(const pipeline_t *p) {
  int n = 0;
  for (int a = 0; a < ART_COUNT; ++a)
    n += pipeline_ok(p, (art_t)a);
  return n;
}
```

`pipeline_ok` returns true or false, and in C these count as 1 and 0. The sum is the number of assets that passed. The title line of the demo shows it, green for 7 of 7 and red for less.

## New words

| Word | Meaning |
| --- | --- |
| pipeline | a fixed chain of steps from the source to the product |
| asset | a file that belongs to the game but is not code |
| metadata | data about data: how a picture is divided |
| validate | check against rules |
| source file | the file in which you work, here `.aseprite` and `.lua` |
| export | the file made from it, here `.png` and `.json` |
| round up | go to the next whole number |

## The code

```
assets/
  kengine.gpl, pix.lua               <- palette and helpers
  tiles, imp, shotgun, hud, icon, cursor <- .lua, .aseprite and .png each
  imp.json                           <- frames and tags
src/
  main.c        <- entry point
  game.c        <- everything on one screen
  game.h
  pipeline.c    <- metadata of all assets and the checks
  pipeline.h
  palette, tileset, sheet, weapon, hud, icon, cursor (.c and .h) <- 0xA0 to 0xA6
tests/
  pipeline_test.c <- all files, and three kinds of broken ones
```

These files are copied without a change from earlier lessons, where every line is explained. Only the names are listed here:

| Files | From |
| --- | --- |
| `src/palette.h`, `src/palette.c` | `0xA0`: 64 colors |
| `src/tileset.h`, `src/tileset.c` | `0xA1`: tile rectangles |
| `src/sheet.h`, `src/sheet.c` | `0xA2`: frames and tags |
| `src/weapon.h`, `src/weapon.c` | `0xA3`: cooldown and frame |
| `src/hud.h`, `src/hud.c` | `0xA4`: layout |
| `src/icon.h`, `src/icon.c` | `0xA5`: pixel grid |
| `src/cursor.h`, `src/cursor.c` | `0xA6`: hotspot |

```c
// src/main.c
#include "game.h"

int main(void) { return game_run(); }
```

```c
// src/game.h
#ifndef GAME_H
#define GAME_H

// Window width in pixels.
#define SCREEN_W 800
// Window height in pixels.
#define SCREEN_H 450

/**
 * @brief Open the window, run the game loop and close it
 *
 * @param none
 * @return 0 on success
 */
int game_run(void);

#endif // GAME_H
```

```c
// src/pipeline.h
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
```

```c
// src/pipeline.c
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
```

```c
// src/game.c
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
```

The art is finished and lies in `assets/`, so you do not need Aseprite to run the lesson. With Aseprite installed, `make art` draws it again:

```sh
make art
```

`-b` means batch: Aseprite works without opening a window. On another system give the path yourself: `make art ASEPRITE=aseprite`.

## Build and run

```sh
cd lessons/0xA7-aseprite-pipeline-milestone
make run
```

The title says "7 of 7 checks pass". Below it are the 64 colors, eight tiles, a walking imp, the shotgun, the HUD icons and the program icon, and your arrow points at them. Look at the colors: the gold of the K, of the arrow and of the shell is one palette entry.

## Line by line

### `art_t` and `pipeline_t`

The enum gives each asset a number, in the order of the lessons. The struct holds one object of each earlier module: everything the code knows about the art.

### `init_art` and `init_ui`

The same numbers as in the seven lessons. The icon is the only picture loaded here, because `SetWindowIcon` needs its pixels.

### `pipeline_path`

One table with all file names. A wrong number gives an empty path, and loading that fails cleanly.

### `tiles_size`, `sheet_size`, `strip_size`, `single_size`

Four ways to compute a size. `pipeline_size` starts with 0 x 0 and lets the right one fill it in. For the palette it stays 0 x 0, since it is not a picture.

### `colors_ok` and `pipeline_image_ok`

Two loops over all pixels, stopping at the first foreign one. `pipeline_image_ok` checks in the order file, width, height, colors: the cheap questions first.

### `line_ok`, `entries_ok` and `gpl_ok`

`fscanf` with `"%d %d %d %*d"` reads three numbers and skips the fourth; the star means "read and throw away". Each line must match the palette of the code. `gpl_ok` opens the file and closes it again in every case.

### `draw_palette` to `draw_cursor`

One function for each asset, with the calls you know from its lesson. The tiles are drawn at half size, the cursor last.

### `setup` and `teardown`

Check first, then load. `tex` has one place per asset; the loop starts at `ART_TILES`, because the palette has no texture. Whatever was loaded is unloaded at the end.

## Under the hood

- **Check when building, not when playing.** The checks look at about 1.2 million pixels. In a real project they run in `make test`, and the finished game trusts its files.
- **Work for the check.** The largest picture has 524,288 pixels, and each is compared with up to 64 colors. That is fast enough for a test, and a table from color to number would make it faster still.
- **Sources and exports.** Both are kept in the project. Exports can be made again at any time, but a reader without Aseprite needs them.
- **What the check cannot see.** Whether the imp looks good. Rules catch mistakes, not taste.
- **The next asset.** A name in the enum, a path, a size: three lines, and it is checked like all others.

## Testing

`make test` runs `tests/pipeline_test.c`:

- the metadata of the six pictures gives the sizes in the table above
- all seven committed files pass, and the count is 7
- a good picture passes; with a wrong height or a missing file it fails
- one pixel of (254, 255, 255) is enough to fail
- after changing one palette entry in memory, the palette file no longer matches, and the count drops
- a path exists for assets only

## Common mistakes

- **`return 7`.** A number that is written down does not check anything.
- **Sizes written twice.** The code cuts by one number and the test checks the other.
- **Rounding rows down.** The last frames are missing.
- **Only looking at the picture.** One foreign color is invisible, until a palette swap leaves it behind.
- **Exporting by hand.** One forgotten option, and the sheet has other columns. Use `make art`.
- **Editing the PNG.** The next export overwrites it. Work in the source.

## Checkpoint

Before moving on, check that you can say yes to each line:

- The title is green and says "7 of 7".
- Rename `assets/hud.png` for a moment: the title is red, says "6 of 7", and the icons are gone. Rename it back.
- `make test` prints no assertion message, and fails while a file is renamed.
- With Aseprite installed, `make art` runs without an error, and `make test` still passes.

## Exercises

1. Add an asset.
2. Print what is wrong.
3. Name the foreign pixel.
4. Repair instead of refuse.
5. Make the check a program of its own.
6. Reload while running.
7. Compute the memory of all textures.
8. Find unused colors.

## Answers

1. A pistol strip: `ART_PISTOL` before `ART_COUNT`, a path, and `4 * 512` by 256 in `strip_size`. The tests expect 7 in two places; make it 8.
2. Return an enum instead of a `bool`: missing, size, color. Print the path and the reason.
3. Keep x, y and color of the first bad pixel and print them: "imp.png (12, 40): 254 255 255".
4. Replace foreign pixels with `palette_nearest` and export the picture. That is the converter of exercise 4 in `0xA0`.
5. A second `main` that returns 0 for 7 of 7 and 1 otherwise. A `Makefile` rule can then stop the build.
6. Check `GetFileModTime` of each picture once per second, and load the texture again when it changes. Save in Aseprite and watch the game change.
7. Width times height times 4: 541,836 + 2,097,152 + 2,097,152 + 16,384 + 16,384 + 4,096 = 4,773,004 bytes, about 4.6 MB.
8. Mark each entry that `palette_find` returns while checking, and print the rest. They are free to be exchanged.

## What you learned

- A pipeline makes the way from drawing to game repeatable.
- The expected size of a picture is computed from the numbers that cut it.
- Every pixel can be checked against the palette.
- A count is only worth something when it is counted.
- Sources are edited, exports are made.
- A broken file is found by a test and not by a player.

## Next

[Lesson 0xA8 - Animation Tags](chapter-0xA8-animation-tags.md): a player that knows which tag is running and since when.
