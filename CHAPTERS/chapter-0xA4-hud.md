# Lesson 0xA4 - HUD

> **Before you start:** [Lesson 0xA3 - Weapons](chapter-0xA3-weapons.md)
>
> **Goal:** the readout with real pictures. A heart, a shield, a shell and a star from Aseprite; a layout that places bars, numbers and icons for any window size; and a test that proves nothing overlaps.
>
> **Files:** [`lessons/0xA4-hud/`](../lessons/0xA4-hud/)

Controls: `Tab` shows the outlines of all regions, `Esc` quit.

By the end you will be able to explain why positions are computed from the edges, how an icon finds its place next to a region, what "inside a rectangle" means at the edges, and how to test a layout without looking at it.

## What you need

- Lesson `0x93` (HUD) finished
- Lesson `0xA2` (enemy sheet) for cutting frames out of a strip
- `clang-format` for the format check

## Layout is data

`0x93` drew the bars at fixed places. Here the places come first, as four rectangles, and the drawing follows them:

| Region | Place | Size |
| --- | --- | --- |
| health | 50 from the left, 74 above the bottom | 200 x 12 |
| armor | 50 from the left, 32 above the bottom | 200 x 12 |
| ammo | 90 from the right, 42 above the bottom | 80 x 32 |
| score | 90 from the right, 10 from the top | 80 x 32 |

Everything is measured from the nearest edge. In a window of 800 x 450 the ammo region starts at `800 - 90 = 710`; in one of 1280 x 720 at 1190. It stays in its corner. Think of a sticker in the corner of a page: it does not matter how large the page is.

## Every region has an icon

`assets/hud.png` is a strip of four icons, 32 x 32 pixels each: heart, shield, shell, star. An icon sits 8 pixels to the left of its region, on the same middle line:

```c
hud_rect_t hud_icon(const hud_rect_t *r) {
  int y = r->y + (r->h - HUD_ICON) / 2;
  return hud_rect(r->x - HUD_GAP - HUD_ICON, y, HUD_ICON, HUD_ICON);
}
```

The health bar in a 450-pixel window lies at (50, 376) and is 12 high. The icon is 32 high, so `(12 - 32) / 2 = -10`: it starts 10 pixels above the bar, at y = 366, and ends 10 below it, at 398. To the left: `50 - 8 - 32 = 10`.

This is where the layout must leave room. The icon of the armor bar starts at `418 - 10 = 408`, ten pixels below the heart. Bars that are 20 pixels apart, as in an earlier version of this lesson, look fine without icons; with icons they overlap.

## Inside or outside?

```c
return x >= r->x && x < r->x + r->w && y >= r->y && y < r->y + r->h;
```

A region with x = 10 and a width of 30 covers the pixels 10 to 39. That is 30 pixels. Pixel 40 belongs to the neighbor. So the left edge uses `>=` and the right edge `<`. With `<=` on both sides a click on the border would hit two buttons at once.

## New words

| Word | Meaning |
| --- | --- |
| layout | where things are on the screen |
| region | a rectangle reserved for one thing |
| anchor | the edge or corner from which a position is measured |
| icon | a small picture that stands for a word |
| strip | a sheet with a single row |
| overlap | two rectangles share at least one pixel |
| half-open | the first edge belongs to it, the last one does not |

## The code

```
assets/
  kengine.gpl  <- the palette from 0xA0
  pix.lua      <- drawing helpers from 0xA1
  hud.lua      <- draws the icons
  hud.aseprite <- the drawing
  hud.png      <- the strip the game loads
src/
  main.c       <- entry point
  game.c       <- bars, numbers, icons
  game.h
  hud.c        <- regions, icon places, inside test
  hud.h
tests/
  hud_test.c   <- on screen, no overlap, edges, the image
```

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
// src/hud.h
#ifndef HUD_H
#define HUD_H

#include <stdbool.h>

// Icon size, and the distance from an icon to its region.
#define HUD_ICON 32
#define HUD_GAP 8

/**
 * @brief A rectangle on the screen, in whole pixels
 */
typedef struct {
  int x; // Left.
  int y; // Top.
  int w; // Width.
  int h; // Height.
} hud_rect_t;

/**
 * @brief Where everything goes; each region leaves room for an icon on its left
 */
typedef struct {
  hud_rect_t health; // Health bar.
  hud_rect_t armor;  // Armor bar.
  hud_rect_t ammo;   // Ammo counter.
  hud_rect_t score;  // Score counter.
} hud_layout_t;

/**
 * @brief Place the regions for a screen size
 *
 * @param h layout
 * @param screen_w screen width
 * @param screen_h screen height
 * @return none
 */
void hud_layout_init(hud_layout_t *h, int screen_w, int screen_h);

/**
 * @brief Make a rectangle
 *
 * @param x left
 * @param y top
 * @param w width
 * @param ht height
 * @return rectangle
 */
hud_rect_t hud_rect(int x, int y, int w, int ht);

/**
 * @brief Place of the icon that belongs to a region
 *
 * @param r region
 * @return 32x32 square to its left, on the same middle line
 */
hud_rect_t hud_icon(const hud_rect_t *r);

/**
 * @brief Whether a point is inside
 *
 * @param r rectangle
 * @param x point x
 * @param y point y
 * @return true from the left and top edge up to, not including, the right and
 * bottom edge
 */
bool hud_contains(const hud_rect_t *r, int x, int y);

#endif // HUD_H
```

```c
// src/hud.c
#include "hud.h"

hud_rect_t hud_rect(int x, int y, int w, int ht) {
  return (hud_rect_t){x, y, w, ht};
}

void hud_layout_init(hud_layout_t *h, int screen_w, int screen_h) {
  h->health = hud_rect(50, screen_h - 74, 200, 12);
  h->armor = hud_rect(50, screen_h - 32, 200, 12);
  h->ammo = hud_rect(screen_w - 90, screen_h - 42, 80, 32);
  h->score = hud_rect(screen_w - 90, 10, 80, 32);
}

hud_rect_t hud_icon(const hud_rect_t *r) {
  int y = r->y + (r->h - HUD_ICON) / 2;
  return hud_rect(r->x - HUD_GAP - HUD_ICON, y, HUD_ICON, HUD_ICON);
}

bool hud_contains(const hud_rect_t *r, int x, int y) {
  return x >= r->x && x < r->x + r->w && y >= r->y && y < r->y + r->h;
}
```

```c
// src/game.c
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
```

The art is finished and lies in `assets/`, so you do not need Aseprite to run the lesson. With Aseprite installed, `make art` draws it again:

```sh
make art
```

`-b` means batch: Aseprite works without opening a window. On another system give the path yourself: `make art ASEPRITE=aseprite`.

## Build and run

```sh
cd lessons/0xA4-hud
make run
```

Heart and shield stand before their bars, the shell and the star before their numbers. Press `Tab`: eight pink outlines appear, one for each region and each icon, and none touches another.

## Line by line

### `hud_rect`

Makes a rectangle from four numbers. The coordinates are whole numbers, since the HUD is drawn on whole pixels.

### `hud_layout_init`

The table from above, one line per region. The window size is a parameter, so the test can try any size.

### `hud_icon` and `hud_contains`

Explained above.

### The icon numbers

`enum { ICON_HEART, ICON_SHIELD, ICON_SHELL, ICON_STAR }` gives 0, 1, 2 and 3, in the order of the strip. `icon * 32` is the left edge of the source rectangle.

### `draw_icon`

Cuts one icon out of the strip and draws it at the place `hud_icon` computed.

### `draw_bar`

Icon, gray background, colored part. A value of 75 fills `200 * 75 / 100 = 150` pixels. Multiplying first matters: `75 / 100` in whole numbers is 0.

### `draw_number`

Icon and number. The text is 24 high and starts 4 pixels below the top of the 32-pixel region, so it stands in the middle.

### `draw_outline` and `draw_outlines`

A tool for you, not for the player. When something looks wrong, show the rectangles.

## Under the hood

- **Icons need no translation.** A heart is understood everywhere; "HP" has to be explained.
- **Shape before color.** All four icons differ in shape. Somebody who cannot tell red from green still tells a heart from a shield.
- **One texture for all icons.** Four draws from one image are cheaper than four images; the same reason as for tiles.
- **Large screens.** On a 4K monitor 32 pixels are tiny. Lay the HUD out for 800 x 450 and scale everything by a whole number.
- **Mouse and HUD.** `hud_contains` also answers "is the mouse over this button?".

## Testing

`make test` runs `tests/hud_test.c`:

- in windows of 800 x 450, 1280 x 720 and 640 x 360, all four regions and all four icons lie on the screen, and none of the 28 pairs overlaps
- the icon of a bar at (50, 376) stands at (10, 366)
- the center and the left and top edge of a rectangle are inside; one pixel beyond each edge is outside
- the strip is 128 x 32

Eight boxes have `8 * 7 / 2 = 28` pairs. Nobody checks 28 pairs by eye in three window sizes, but a loop does it.

## Common mistakes

- **Fixed coordinates.** In another window the score is in the middle or gone.
- **Placing the bars before the icons are known.** Then there is no room.
- **`<=` at the right edge.** Neighbors share a line of pixels.
- **Dividing before multiplying.** The bar is empty until the value reaches 100.
- **Testing one region.** The error is always in the other three.

## Checkpoint

Before moving on, check that you can say yes to each line:

- With `Tab` you see eight outlines, and none touches another.
- Change `SCREEN_W` in `game.h` to 1000: ammo and score move to the new right edge. Change it back.
- Change the armor row from 32 to 54: `make test` fails, because the icons overlap. Change it back.
- `make test` prints no assertion message.

## Exercises

1. Compute the place of the star.
2. Add a key icon.
3. Flash the heart at low health.
4. Show the numbers in the bars.
5. React to the mouse.
6. Center a region at the top.
7. Find the smallest window that works.
8. Scale the HUD.

## Answers

1. The score region is at (710, 10) and 32 high: `x = 710 - 40 = 670`, `y = 10 + 0 = 10`.
2. Make the strip 160 wide, draw at x = 128, add a region and `ICON_KEY`. The test needs `BOXES` 10 and one more line in `collect`.
3. Draw it only when `value > 25 || (int)(GetTime() * 4) % 2`.
4. `DrawText(TextFormat("%d", value), r->x + 4, r->y, 10, RAYWHITE)`.
5. If `hud_contains(&h.ammo, GetMouseX(), GetMouseY())`, draw a line of help such as "shells for the shotgun".
6. `x = (screen_w - w) / 2`. For a boss bar 400 wide that is 200 in an 800-pixel window.
7. Call `check_layout` with smaller and smaller sizes. The bars reach to 250 and the shell starts at `w - 130`, so below 380 pixels they touch.
8. Compute the layout for 800 x 450, and multiply every rectangle by `GetScreenHeight() / 450` when drawing.

## What you learned

- A layout is a list of rectangles measured from the edges.
- An icon place is computed from its region.
- Rectangles include their first edge and not their last.
- A test can prove that a layout fits and nothing overlaps.
- Outlines on a key make layout errors visible.

## Next

[Lesson 0xA5 - Icon](chapter-0xA5-icon.md): the face of the program outside its window.
