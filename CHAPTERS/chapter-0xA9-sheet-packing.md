# Lesson 0xA9 - Sheet Packing

> **Before you start:** [Lesson 0xA8 - Animation Tags](chapter-0xA8-animation-tags.md)
>
> **Goal:** pack rectangles into an atlas. A shelf packer puts each rectangle next to the last one, starts a new row when the current one is full, and refuses what cannot fit.
>
> **Files:** [`lessons/0xA9-sheet-packing/`](../lessons/0xA9-sheet-packing/)

Controls: `Space` adds the next rectangle, `R` starts again, `Esc` quits.

By the end you will be able to place rectangles by hand with the shelf rule, explain why a small gap is kept between pictures, and say what happens to a rectangle that does not fit.

## What you need

- Lesson `0xA8` (animation tags) finished
- `clang-format` for the format check

## Books on shelves

An **atlas** is one large picture that holds many small ones. Drawing from one atlas is faster than switching between fifty separate files. Somebody has to decide where each small picture goes, and a program can do it.

The method here works like filling a bookcase. Put the first book at the left. Put the next one beside it. When a book does not fit on the shelf any more, start a new shelf above the *tallest* book of the current one. This is **shelf packing**. It wastes a little room above short books, and it is short enough to understand completely.

## The gap

When a graphics card enlarges or shrinks a picture it may mix neighbouring pixels. If two pictures touch, a line of the neighbour can show up at the edge. This is called **bleeding**. One empty pixel between pictures, `PACK_PAD`, keeps them apart, sideways and up and down alike.

## A worked example

The atlas of the demo is 200 pixels wide and 100 high:

| Add | Fits beside the last one? | Place |
| --- | --- | --- |
| 60x30 | first one | x 0, y 0 |
| 70x20 | 61 + 70 = 131, yes | x 61, y 0 |
| 50x40 | 132 + 50 = 182, yes | x 132, y 0 |
| 40x25 | 183 + 40 = 223, no | new shelf: x 0, y 41 |
| 220x10 | wider than the atlas | refused |
| 90x30 | 41 + 90 = 131, yes | x 41, y 41 |

The new shelf starts at y 41 because the tallest rectangle above is 40 high, plus 1 pixel of gap.

## New words

| Word | Meaning |
| --- | --- |
| pack | place rectangles in an atlas |
| atlas | one image holding many sprites |
| shelf | a row of rectangles |
| wrap | move to the next row |
| overflow | no room left |
| cursor | the next placement point |
| row height | the tallest rect in the row |
| padding | empty pixels kept between pictures |
| bleeding | a line of a neighbour showing up at the edge of a picture |
| commit | make a change only after everything has been checked |

## The code

```text
src/
  main.c  <- entry point
  game.h  <- window size and game_run
  pack.h  <- A shelf packer for sprite atlases
  pack.c  <- A shelf packer for sprite atlases
  game.c  <- the demo window
tests/pack_test.c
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
// src/pack.h
#ifndef PACK_H
#define PACK_H

#include <stdbool.h>

// Maximum packed rectangles.
#define PACK_MAX 16
// Empty pixels kept to the right of and below every rectangle.
#define PACK_PAD 1

/**
 * @brief A packed rectangle
 */
typedef struct {
  int x; // Left.
  int y; // Top.
  int w; // Width.
  int h; // Height.
} pack_rect_t;

/**
 * @brief A shelf packer
 */
typedef struct {
  int w;                       // Atlas width.
  int h;                       // Atlas height.
  pack_rect_t rects[PACK_MAX]; // Packed rectangles.
  int count;                   // Number packed.
  int x;                       // Current x.
  int y;                       // Current y.
  int row_h;                   // Current row height.
} packer_t;

/**
 * @brief Start an empty packer
 *
 * @param p packer
 * @param w atlas width
 * @param h atlas height
 * @return none
 */
void packer_init(packer_t *p, int w, int h);

/**
 * @brief Pack a rectangle
 *
 * @param p packer
 * @param w width
 * @param h height
 * @return true when it fits
 */
bool packer_add(packer_t *p, int w, int h);

/**
 * @brief Number packed
 *
 * @param p packer
 * @return count
 */
int packer_count(const packer_t *p);

/**
 * @brief Packed rectangle at an index
 *
 * @param p packer
 * @param i index
 * @return rectangle, or zero when out of range
 */
pack_rect_t packer_rect(const packer_t *p, int i);

#endif // PACK_H
```

```c
// src/pack.c
#include "pack.h"

void packer_init(packer_t *p, int w, int h) {
  p->w = w > 0 ? w : 1;
  p->h = h > 0 ? h : 1;
  p->count = 0;
  p->x = 0;
  p->y = 0;
  p->row_h = 0;
}

/**
 * @brief Whether a rectangle fits at a position
 *
 * @param p packer
 * @param x left
 * @param y top
 * @param r rectangle size
 * @return true when no edge passes the atlas edge
 */
static bool fits(const packer_t *p, int x, int y, pack_rect_t r) {
  return r.w <= p->w - x && r.h <= p->h - y;
}

/**
 * @brief Place a rectangle and move the cursor behind it
 *
 * @param p packer
 * @param r rectangle with its position set
 * @return none
 */
static void place_rect(packer_t *p, pack_rect_t r) {
  p->row_h = r.y == p->y && p->row_h > r.h ? p->row_h : r.h;
  p->x = r.x + r.w + PACK_PAD;
  p->y = r.y;
  p->rects[p->count++] = r;
}

/**
 * @brief Choose a position in this row or the next
 *
 * @param p packer, not changed
 * @param r rectangle, receives its position
 * @return true when a position was found
 */
static bool find_spot(const packer_t *p, pack_rect_t *r) {
  r->x = p->x, r->y = p->y;
  if (fits(p, r->x, r->y, *r))
    return true;
  r->x = 0, r->y = p->y + p->row_h + PACK_PAD;
  return fits(p, r->x, r->y, *r);
}

bool packer_add(packer_t *p, int w, int h) {
  pack_rect_t r = {0, 0, w, h};
  if (w <= 0 || h <= 0 || p->count >= PACK_MAX || !find_spot(p, &r))
    return false;
  place_rect(p, r);
  return true;
}

int packer_count(const packer_t *p) { return p->count; }

pack_rect_t packer_rect(const packer_t *p, int i) {
  if (i < 0 || i >= p->count)
    return (pack_rect_t){0};
  return p->rects[i];
}
```

```c
// src/game.c
#include "game.h"
#include "pack.h"
#include "raylib.h"

// Title shown at the top of the window.
#define TITLE "Sheet Packing"
// Key help shown at the bottom.
#define KEYS "Space add the next rectangle  R start again  Esc quit"

// Atlas size in pixels.
#define ATLAS_W 200
#define ATLAS_H 100
// Size on screen compared with the atlas.
#define ZOOM 3

// Sizes to pack, in order; the fifth is wider than the atlas.
static const int sizes[][2] = {{60, 30}, {70, 20},  {50, 40},
                               {40, 25}, {220, 10}, {90, 30},
                               {64, 25}, {60, 25},  {100, 40}};
// Number of sizes.
#define SIZES ((int)(sizeof(sizes) / sizeof(sizes[0])))

// The packer, the next size to try and how many did not fit.
static packer_t p;
static int next;
static int refused;

/**
 * @brief Empty the atlas
 *
 * @param none
 * @return none
 */
static void restart(void) {
  packer_init(&p, ATLAS_W, ATLAS_H);
  next = 0;
  refused = 0;
}

/**
 * @brief Read the keys
 *
 * @param none
 * @return none
 */
static void update(void) {
  if (IsKeyPressed(KEY_R))
    restart();
  if (!IsKeyPressed(KEY_SPACE) || next >= SIZES)
    return;
  refused += packer_add(&p, sizes[next][0], sizes[next][1]) ? 0 : 1;
  next++;
}

/**
 * @brief Draw one packed rectangle
 *
 * @param i index
 * @return none
 */
static void draw_rect(int i) {
  pack_rect_t r = packer_rect(&p, i);
  int x = 40 + r.x * ZOOM, y = 80 + r.y * ZOOM;
  DrawRectangle(x, y, r.w * ZOOM, r.h * ZOOM, Fade(SKYBLUE, 0.5f));
  DrawRectangleLines(x, y, r.w * ZOOM, r.h * ZOOM, DARKBLUE);
  DrawText(TextFormat("%d: %dx%d", i, r.w, r.h), x + 4, y + 4, 16, DARKGRAY);
}

/**
 * @brief Draw the counts and the next size
 *
 * @param none
 * @return none
 */
static void draw_status(void) {
  int done = packer_count(&p);
  DrawText(TextFormat("packed %d  refused %d", done, refused), 40, 388, 20,
           MAROON);
  if (next < SIZES)
    DrawText(TextFormat("next %dx%d", sizes[next][0], sizes[next][1]), 400, 388,
             20, DARKGRAY);
}

/**
 * @brief Draw the atlas and its rectangles
 *
 * @param none
 * @return none
 */
static void draw_body(void) {
  DrawRectangleLines(40, 80, ATLAS_W * ZOOM, ATLAS_H * ZOOM, GRAY);
  for (int i = 0; i < packer_count(&p); ++i)
    draw_rect(i);
  draw_status();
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
  DrawText(TITLE, 40, 24, 36, MAROON);
  draw_body();
  DrawText(KEYS, 40, 416, 16, GRAY);
  EndDrawing();
}

/**
 * @brief Run the game loop until the window closes
 *
 * @param none
 * @return none
 */
static void loop(void) {
  SetTargetFPS(60);
  while (!WindowShouldClose()) {
    update();
    draw();
  }
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0xA9");
  restart();
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0xA9-sheet-packing
make run
```

The window shows an empty atlas, three times enlarged. Press `Space` nine times. The fifth size, 220x10, is wider than the atlas and the count `refused` goes up. The last one, 100x40, finds no shelf high enough and is refused too.

## Line by line

### `fits`

```c
static bool fits(const packer_t *p, int x, int y, pack_rect_t r) {
  return r.w <= p->w - x && r.h <= p->h - y;
}
```

`p->w - x` is the room to the right of `x`. A rectangle fits when it is no wider than that room and no higher than the room below `y`. For the 220 wide rectangle at `x = 0` the room is 200, and 220 <= 200 is false. Writing it as a subtraction also avoids `x + r.w`, which could overflow for a gigantic width.

### `find_spot`

```c
static bool find_spot(const packer_t *p, pack_rect_t *r) {
  r->x = p->x, r->y = p->y;
  if (fits(p, r->x, r->y, *r))
    return true;
  r->x = 0, r->y = p->y + p->row_h + PACK_PAD;
  return fits(p, r->x, r->y, *r);
}
```

The packer is `const` here: this function may look, not touch. It tries the current shelf first. If that fails, it tries the start of a new shelf: `p->y + p->row_h + PACK_PAD` is the top of this shelf, plus its tallest rectangle, plus the gap. If that fails as well, the answer is `false` and nothing has changed.

### `place_rect`

```c
static void place_rect(packer_t *p, pack_rect_t r) {
  p->row_h = r.y == p->y && p->row_h > r.h ? p->row_h : r.h;
  p->x = r.x + r.w + PACK_PAD;
  p->y = r.y;
  p->rects[p->count++] = r;
}
```

Only now is the packer changed. The first line keeps the height of the tallest rectangle on the shelf: if `r` went on the same shelf and the old height is larger, the old height stays, otherwise the height of `r` counts. Then the cursor moves past the new rectangle and the gap, and the rectangle is stored.

### `packer_add`

```c
bool packer_add(packer_t *p, int w, int h) {
  pack_rect_t r = {0, 0, w, h};
  if (w <= 0 || h <= 0 || p->count >= PACK_MAX || !find_spot(p, &r))
    return false;
  place_rect(p, r);
  return true;
}
```

A width or height of 0 or less makes no sense, and `PACK_MAX` limits the array. `||` stops at the first true part, so `find_spot` runs only for a sensible size. A `false` leaves the packer exactly as it was. That matters: if a refused rectangle had already opened a new shelf, the free room on the old one would be lost for everyone after it.

### `packer_rect`

```c
pack_rect_t packer_rect(const packer_t *p, int i) {
  if (i < 0 || i >= p->count)
    return (pack_rect_t){0};
  return p->rects[i];
}
```

A number outside the list gives a rectangle of zeros instead of reading memory that belongs to something else.

### The demo

```c
static void update(void) {
  if (IsKeyPressed(KEY_R))
    restart();
  if (!IsKeyPressed(KEY_SPACE) || next >= SIZES)
    return;
  refused += packer_add(&p, sizes[next][0], sizes[next][1]) ? 0 : 1;
  next++;
}
```

Each press of `Space` offers the next size from the table. `? 0 : 1` adds 1 to `refused` when the packer said no.

## Under the hood

- **Order matters.** Sorting the rectangles from tall to short first puts tall ones on the same shelf and wastes less. Real tools do that before packing.
- **How much is wasted?** After nine presses the demo atlas holds seven rectangles with 60x30 + 70x20 + 50x40 + 40x25 + 90x30 + 64x25 + 60x25 = 12000 pixels, out of 200x100 = 20000. That is 60 percent.
- **Better packers** remember every free hole, not only the end of the last shelf. They fill an atlas to 90 percent and more, and take a few hundred lines.
- **Atlas sizes** are usually powers of two, such as 1024 or 2048, because older graphics cards required it and it still suits their memory.

## Testing

`make test` runs `tests/pack_test.c`:

- an empty packer, the first rectangle at the origin, the second beside it
- a full row continues at `20 + PACK_PAD` below a rectangle 20 high
- the gap sideways is `PACK_PAD` too
- 51 pixels do not fit in an atlas 50 wide, 50 do
- a refused rectangle does not move the place of the next one
- 20 rectangles of mixed sizes are compared in pairs, and no two share a pixel

The last test does not care how the packer works. It checks the promise that matters, so it stays useful if you replace the method.

## Common mistakes

- **No wrap.** Rectangles overlap.
- **No overflow check.** Writing past the atlas.
- **Ignoring row height.** Rows collide.
- **No invalid check.** Zero sizes are packed.
- **No count limit.** The array overflows.
- **Wrong origin.** The first rect is offset.
- **Mixing packer and renderer.** The module grows.
- **No tests.** A bad pack ships.

## Checkpoint

1. `make test` ends without an error.
2. In the demo, the fourth rectangle appears on a second shelf, and `refused 1` shows after the fifth press.
3. After nine presses the text reads `packed 7  refused 2`.
4. Set `PACK_PAD` to 0 in `src/pack.h`, run again, and the rectangles touch. Set it back to 1.

## Exercises

1. By hand: an atlas is 100 wide. Add 60x20, then 60x10. Where does the second one go?
2. Sort the demo sizes from tall to short and compare how many fit.
3. Show the used area in percent on screen.
4. Add `packer_free_height`, the pixels left below the last shelf.
5. Try each rectangle turned by 90 degrees when it does not fit upright.

## Answers

1. 61 + 60 = 121 is wider than 100, so it opens a new shelf at x 0, y 21 (20 high plus the gap of 1).
2. Reorder the table by the second number, largest first: 50x40, 100x40, 60x30, 90x30, 40x25, 64x25, 60x25, 70x20. Then count again in the demo.
3. Add up `r.w * r.h` for every packed rectangle, multiply by 100 and divide by `ATLAS_W * ATLAS_H`.
4. Return `p->h - (p->y + p->row_h)`.
5. When `packer_add(p, w, h)` returns `false`, call `packer_add(p, h, w)`. Remember in a flag that the picture must be drawn turned.

## What you learned

- Shelf packing fills rows from left to right.
- A new shelf starts below the tallest rectangle and the gap.
- A gap of one pixel prevents bleeding.
- Look first, change afterwards: a refusal must leave no trace.
- A rectangle wider than the atlas can never fit.
- A test for "no overlap" checks the promise, not the method.

## Next

[Lesson 0xAA - Tiled Schema](chapter-0xAA-tiled-schema.md): write down the rules a map file must follow, and check real files against them.
