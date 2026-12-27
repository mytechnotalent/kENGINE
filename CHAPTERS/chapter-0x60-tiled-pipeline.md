# Lesson 0x60 - Tiled Pipeline

> **Before you start:** [Lesson 0x5F - 3D Milestone](chapter-0x5F-3d-milestone.md)
>
> **Goal:** turn Tiled's tile data into pixels. Slice a tileset image into tiles, decode the GID flip flags, and draw a tile grid with per-tile flips and mirroring. The slicing and flag math are tested.
>
> **Files:** [`lessons/0x60-tiled-pipeline/`](../lessons/0x60-tiled-pipeline/)

The window shows a 16x10 grid of tiles, many flipped, drawn from a generated 4x4 tileset, with the atlas in the corner.

By the end you will be able to explain tile ids versus GIDs, how a tileset is sliced with margin and spacing, how flip flags are drawn, and what the diagonal flag does.

## What you need

- Lesson `0x5F` finished (the 3D milestone)
- Lesson `0x1B` for the Tiled JSON side
- `clang-format` for the format check

## Where this sits

`0x1B` parsed a Tiled map's JSON and extracted the raw GIDs of a tile layer. That is half the pipeline. The other half is:

```
GID stream + tileset image -> source rectangles -> textured quads on screen
```

This lesson does that second half with the tileset math in a tested module.

## Tilesets

A tileset is one image sliced into a grid of tiles, plus metadata:

```c
typedef struct {
  int columns; // Tiles per row.
  int tile_w;  // Tile width.
  int tile_h;  // Tile height.
  int margin;  // Border around the image.
  int spacing; // Gap between tiles.
} tileset_t;
```

Tiled exports those numbers (`columns`, `tilewidth`, `margin`, `spacing`) in the map JSON or an external `.tsj`. In this module a tile id is **1-based**: 1 is the first tile of the tileset and 0 means empty. So tile `id` sits at:

```
i   = id - 1
col = i % columns
row = i / columns
x   = margin + col * (tile_w + spacing)
y   = margin + row * (tile_h + spacing)
```

The margin and spacing exist because artists often pack tiles with borders or gutters.

## More than one tileset: `firstgid`

A map can use several tilesets, but a cell stores only one number. Tiled solves this by giving every tileset its own range of numbers. The first number of the range is the tileset's `firstgid`:

```
tileset      tiles   firstgid   its GIDs
stone.png     100        1        1..100
wood.png       16      101      101..116
```

GID 105 is therefore not tile 105 of anything. It is the fifth tile of `wood.png`:

```
105 - 101 + 1 = 5
```

```c
int tile_local(unsigned gid, int firstgid) {
  int id = tile_id(gid);
  return firstgid > 0 && id >= firstgid ? id - firstgid + 1 : 0;
}
```

A result of 0 means "not in this tileset". To find the right tileset for a GID, take the one with the largest `firstgid` that is not above it. Tiled's own documents number tiles inside a tileset from 0, so there the same tile is called 4; our module counts from 1 to keep 0 for "empty".

This lesson draws one tileset, and the first tileset of a map always has `firstgid` 1, so the GID without its flags is already the tile id.

## GIDs and flags

A GID (global id) is a tile number plus flags in the top three bits:

```
0x80000000  horizontal flip
0x40000000  vertical flip
0x20000000  diagonal flip
0x1FFFFFFF  the id mask
```

`0x1B` masked them away to read the id; here they are the point:

```c
int tile_id(unsigned gid) { return (int)(gid & TILE_MASK); }
bool tile_flip_h(unsigned gid) { return (gid & TILE_FLIP_H) != 0u; }
```

Empty cells are GID 0 and draw nothing.

## Drawing flips

A horizontal flip is the same trick as flipping a render target (`0x25`) or mirroring a sprite (`0x50`): a source rectangle with a **negative width**. The corner does not move.

```c
if (tile_flip_h(gid))
  r.width = -r.width;
if (tile_flip_v(gid))
  r.height = -r.height;
```

`DrawTexturePro` reads the minus sign as "mirror this rectangle". It takes the size without the sign, starts at the same corner and swaps the two edges. Tile 2 of a sheet with 20-pixel tiles covers pixel columns 20 to 40:

```
plain    {20, 0,  20, 20}   left edge shows column 20, right edge column 40
flipped  {20, 0, -20, 20}   left edge shows column 40, right edge column 20
```

Do not add the width to `x` first. `{40, 0, -20, 20}` looks like a sensible way to say "start at the far edge and go back", but raylib would then read columns 40 to 60, which is tile 3, the neighbor.

## The diagonal flag is a transpose

`D` swaps rows and columns: the pixel at column 3, row 1 moves to column 1, row 3. That is called a transpose, and it is a reflection across the line from the top-left to the bottom-right corner. Combined with H and V it produces the eight orientations of a square:

```
none       as drawn
H          mirror left-right
V          mirror top-bottom
H + V      rotate 180
D          transpose
D + H      rotate 90 clockwise
D + V      rotate 270 clockwise
D + H + V  transpose across the other diagonal
```

The order matters: apply D first, then H, then V. Check one corner for D + H: the top-left corner stays put under D, then H carries it to the top-right. A quarter turn clockwise does the same. Our demo draws only H and V through negative rectangles; the diagonal needs a rotation, which `DrawTexturePro`'s rotation parameter could do with a swapped destination rectangle - an exercise.

## The demo

A generated 4x4 tileset (128x128, colored tiles with a brightness pattern that makes orientation visible), and a 16x10 grid where each cell's GID comes from a formula plus some flip flags. Every cell draws with its own source rectangle and destination cell. The atlas is shown small in the corner, so you can match a drawn tile to its source.

## New words

| Word | Meaning |
| --- | --- |
| tileset | image plus slicing metadata |
| tile id | 1-based index into one tileset |
| firstgid | the GID of a tileset's first tile |
| GID | global id: tile id plus flags |
| flag mask | bits reserved above the id |
| horizontal/vertical flip | mirrored drawing |
| diagonal flip | transpose, combined for rotations |
| atlas | the packed tileset image |
| spacing / margin | gutters and borders in the atlas |
| source rectangle | the part of the atlas to draw |
| destination rectangle | where it lands on screen |

## The code

```
src/
  main.c      <- entry point
  game.c      <- atlas, grid and drawing
  game.h
  tileset.c   <- id, rect and flags
  tileset.h
tests/
  tileset_test.c <- id, rect, empty, flips, flags, second tileset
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
// src/tileset.h
#ifndef TILESET_H
#define TILESET_H

#include "raylib.h"
#include <stdbool.h>

// Tiled's GID flag bits.
#define TILE_FLIP_H 0x80000000u
#define TILE_FLIP_V 0x40000000u
#define TILE_FLIP_D 0x20000000u
// Mask for the tile id.
#define TILE_MASK 0x1FFFFFFFu

/**
 * @brief A sliced tileset image
 */
typedef struct {
  int columns; // Tiles per row.
  int tile_w;  // Tile width.
  int tile_h;  // Tile height.
  int margin;  // Border around the image.
  int spacing; // Gap between tiles.
} tileset_t;

/**
 * @brief Tile id of a GID
 *
 * @param gid global id with flags
 * @return id, 0 for empty
 */
int tile_id(unsigned gid);

/**
 * @brief Tile id inside one of a map's tilesets
 *
 * @param gid global id with flags
 * @param firstgid the tileset's firstgid from the map file
 * @return 1 for the tileset's first tile, 0 when the tile is not in it
 */
int tile_local(unsigned gid, int firstgid);

/**
 * @brief Source rectangle of a tile id
 *
 * @param t tileset
 * @param id tile id, 1-based
 * @return rectangle, zero for id 0
 */
Rectangle tile_rect(const tileset_t *t, int id);

/**
 * @brief Source rectangle for a GID with flips applied
 *
 * A horizontal flip is a negative width, a vertical flip a negative height.
 * The corner stays where it is: DrawTexturePro mirrors inside the rectangle.
 *
 * @param t tileset
 * @param gid global id with flags
 * @return source rectangle
 */
Rectangle tile_rect_gid(const tileset_t *t, unsigned gid);

/**
 * @brief Whether a GID is flipped horizontally
 *
 * @param gid global id
 * @return true when the bit is set
 */
bool tile_flip_h(unsigned gid);

/**
 * @brief Whether a GID is flipped vertically
 *
 * @param gid global id
 * @return true when the bit is set
 */
bool tile_flip_v(unsigned gid);

/**
 * @brief Whether a GID swaps its columns and rows
 *
 * @param gid global id
 * @return true when the bit is set
 */
bool tile_flip_d(unsigned gid);

#endif // TILESET_H
```

```c
// src/tileset.c
#include "tileset.h"

int tile_id(unsigned gid) { return (int)(gid & TILE_MASK); }

int tile_local(unsigned gid, int firstgid) {
  int id = tile_id(gid);
  return firstgid > 0 && id >= firstgid ? id - firstgid + 1 : 0;
}

/**
 * @brief One axis position of a tile
 *
 * @param margin image border
 * @param index tile column or row
 * @param size tile size on the axis
 * @param spacing gap between tiles
 * @return pixel position
 */
static float tile_axis(int margin, int index, int size, int spacing) {
  return (float)(margin + index * (size + spacing));
}

Rectangle tile_rect(const tileset_t *t, int id) {
  if (id <= 0 || t->columns <= 0)
    return (Rectangle){0};
  int i = id - 1;
  float x = tile_axis(t->margin, i % t->columns, t->tile_w, t->spacing);
  float y = tile_axis(t->margin, i / t->columns, t->tile_h, t->spacing);
  return (Rectangle){x, y, (float)t->tile_w, (float)t->tile_h};
}

Rectangle tile_rect_gid(const tileset_t *t, unsigned gid) {
  Rectangle r = tile_rect(t, tile_id(gid));
  if (tile_flip_h(gid))
    r.width = -r.width;
  if (tile_flip_v(gid))
    r.height = -r.height;
  return r;
}

bool tile_flip_h(unsigned gid) { return (gid & TILE_FLIP_H) != 0u; }

bool tile_flip_v(unsigned gid) { return (gid & TILE_FLIP_V) != 0u; }

bool tile_flip_d(unsigned gid) { return (gid & TILE_FLIP_D) != 0u; }
```

```c
// src/game.c
#include "game.h"
#include "tileset.h"
#include "raylib.h"

// Tile size in pixels.
#define TILE 32
// Grid size.
#define COLS 16
#define ROWS 10

// The tileset description.
static const tileset_t TS = {4, TILE, TILE, 0, 0};
// The tileset texture.
static Texture2D tex;
// The tile grid.
static unsigned GRID[ROWS][COLS];

/**
 * @brief Paint one tile of the atlas
 *
 * @param img image
 * @param tx tile column
 * @param ty tile row
 * @return none
 */
static void tile_pixels(Image *img, int tx, int ty) {
  for (int y = 0; y < TILE; ++y)
    for (int x = 0; x < TILE; ++x)
      ImageDrawPixel(img, tx * TILE + x, ty * TILE + y,
                     (Color){(unsigned char)(40 * tx), (unsigned char)(40 * ty),
                             (unsigned char)(90 + 20 * (x / 8 + y / 8)), 255});
}

/**
 * @brief Fill the atlas image
 *
 * @param img image
 * @return none
 */
static void fill_tiles(Image *img) {
  for (int ty = 0; ty < 4; ++ty)
    for (int tx = 0; tx < 4; ++tx)
      tile_pixels(img, tx, ty);
}

/**
 * @brief Build the tileset texture
 *
 * @param none
 * @return texture
 */
static Texture2D make_tileset(void) {
  Image img = GenImageColor(128, 128, BLANK);
  fill_tiles(&img);
  Texture2D t = LoadTextureFromImage(img);
  UnloadImage(img);
  return t;
}

/**
 * @brief GID for one grid cell, with some flip flags
 *
 * @param x column
 * @param y row
 * @return gid
 */
static unsigned cell_gid(int x, int y) {
  unsigned id = (unsigned)((x / 2 + y / 2) % 16 + 1);
  unsigned flip = (x + y) % 3 == 0 ? TILE_FLIP_H : 0u;
  flip |= (x * y) % 5 == 0 ? TILE_FLIP_V : 0u;
  return id | flip;
}

/**
 * @brief Fill the grid
 *
 * @param none
 * @return none
 */
static void fill_grid(void) {
  for (int y = 0; y < ROWS; ++y)
    for (int x = 0; x < COLS; ++x)
      GRID[y][x] = cell_gid(x, y);
}

/**
 * @brief Draw one tile when the atlas has it
 *
 * @param x column
 * @param y row
 * @return none
 */
static void draw_cell(int x, int y) {
  Rectangle src = tile_rect_gid(&TS, GRID[y][x]);
  if (src.width == 0.0f)
    return;
  Rectangle dst = {(float)x * TILE, (float)y * TILE, TILE, TILE};
  DrawTexturePro(tex, src, dst, (Vector2){0}, 0.0f, WHITE);
}

/**
 * @brief Draw the tile grid
 *
 * @param none
 * @return none
 */
static void draw_map(void) {
  for (int y = 0; y < ROWS; ++y)
    for (int x = 0; x < COLS; ++x)
      draw_cell(x, y);
}

/**
 * @brief Draw the tileset atlas small in the corner
 *
 * @param none
 * @return none
 */
static void draw_atlas(void) {
  DrawTextureEx(tex, (Vector2){560, 340}, 0.0f, 0.6f, GRAY);
  DrawText("tileset", 560, 420, 16, GRAY);
}

/**
 * @brief Draw the description
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText("GIDs with flip flags drawn from a sliced tileset", 10, 10, 16,
           DARKGRAY);
  DrawText("H flipped, V flipped, plain", 10, 30, 16, GRAY);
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
  draw_map();
  draw_atlas();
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
    draw();
  }
}

/**
 * @brief Fill the grid and load the atlas
 *
 * @param none
 * @return none
 */
static void game_init(void) {
  fill_grid();
  tex = make_tileset();
  SetTargetFPS(60);
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x60: Tiled");
  game_init();
  loop();
  UnloadTexture(tex);
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x60-tiled-pipeline
make run
```

The grid is drawn from the atlas, with mirrored tiles where the flags demand it.

## Line by line

### `tile_id`

The mask strips the three flag bits, leaving the tile number.

### `tile_local`

Turns a GID into a tile id inside one tileset by subtracting where that tileset starts. The `+ 1` keeps ids 1-based. A GID below `firstgid` belongs to an earlier tileset, so the answer is 0.

### `tile_axis`

One axis: margin plus index times the tile size plus spacing. Used for x and y.

### `tile_rect`

Empty ids return an empty rectangle. Otherwise the 1-based id is shifted to 0-based, split into column and row, and the two axis positions computed. The `columns <= 0` guard prevents a modulo by zero.

### `tile_rect_gid`

The plain rectangle, then the flips: put a minus sign on the width, the height or both. `DrawTexturePro` reads a negative size as "mirror inside this rectangle", so `x` and `y` must stay on the tile.

### `tile_flip_*`

One bit test each - the flags as predicates.

### `tile_pixels`, `fill_tiles`, `make_tileset`

The generated atlas: per tile a color that depends on its column and row (so orientation is visible) and a brightness pattern (so mirroring is visible).

### `cell_gid` and `fill_grid`

The grid formula with some H and V flags set deliberately to exercise the drawing path.

### `draw_map`

Per cell: source rectangle from the GID, skip empties, destination cell, one `DrawTexturePro`. This is the whole map renderer for a tile layer.

### `draw_atlas` and `draw_hud`

The reference atlas and text.

## Under the hood

- **Source rectangles versus UVs.** In a shader you would pass UVs; with raylib's 2D batch a source rectangle is the same data in a different form.
- **Atlas bleeding.** Sampling near a tile edge can pick up the neighbor; margin and spacing (`0x2E`) exist for that, and nearest filtering avoids it at the cost of blockiness.
- **Flip via negative rects** works in 2D; in 3D the equivalent is a flipped UV or a mirrored matrix.
- **The diagonal flag** needs a rotated destination. A negative rectangle can mirror, but it can never swap rows and columns.
- **Image-collection tilesets** have no single atlas - each tile is its own texture - so the GID maps to a texture plus rect instead of one atlas.
- **Tile animations** in Tiled replace one tile with another over time - the GID changes per frame, the pipeline does not.
- **Wang tiles and autotiling** choose tile ids from neighbor rules; the drawing stays identical.
- **Object layers** carry things (spawns, doors) that are not tiles - they become entities, not quads.
- **Tile size versus map size.** A tileset tile can be drawn larger or smaller than the map grid cell - scaling the destination rectangle is all it takes.
- **Filtering.** Pixel art wants nearest filtering; the atlas is a texture like any other (`0x07`).

## Testing

`make test` runs `tests/tileset_test.c` against the real `tileset.c`:

- flags are stripped from ids, and 0 is empty
- rectangles account for margin, spacing and row wrapping (with 4 columns, tile 5 wraps to column 0 of row 1, and tile 6 is column 1)
- an empty tile has an empty rectangle
- H and V flips negate the size, leave the corner where it was, and leave the other axis alone
- each flag predicate reads its own bit
- a tile of a second tileset is counted from that tileset's `firstgid`

The row-wrap test is the one that catches an off-by-one in the `id - 1` conversion.

## Common mistakes

- **Forgetting the 1-based ids.** Tile 1 is the first tile, not the second.
- **Not masking the GID.** Huge ids index past the atlas.
- **Moving the corner for a flip.** Adding the width to `x` makes raylib draw the neighbor tile, mirrored.
- **Forgetting `firstgid`.** The second tileset draws the wrong tiles.
- **Treating the diagonal flag as a mirror.** It is a transpose.
- **Ignoring margin and spacing.** Tiles drift by the gutter.
- **Using the atlas for an image-collection tileset.**
- **Bilinear filtering on pixel art.**
- **Not skipping GID 0.**

## Checkpoint

Before moving on, check that you can say yes to each line:

- The grid shows 16 by 10 tiles, and the small atlas at the bottom right shows all 16 tiles.
- In the grid, pick two neighbors with the same color: one of them is often the mirror image of the other.
- You can turn GID `0x80000002` into "tile 2, mirrored left-right" without running anything.
- `make test` passes. Put `r.x += r.width` back into `tile_rect_gid` and it fails in `test_flips`.

## Exercises

1. Draw the diagonal and combined flags with rotation.
2. Load a real Tiled map JSON with `0x1B` and draw its layer.
3. Support an external `.tsj` tileset.
4. Add tile animations from the map data.
5. Implement Wang-tile autotiling.
6. Add a second layer drawn above the first.
7. Draw object-layer things as markers.
8. Compare nearest and bilinear filtering on the atlas.

## Answers

1. Turn the flags into a rotation and at most one mirror: `D + H` is rotation 90, `D + V` is 270, `H + V` is 180. With `DrawTexturePro`, give the destination the center of the cell and use `{TILE / 2, TILE / 2}` as the origin, so the tile turns around its middle. Plain `D` is rotation 90 plus a vertical flip of the source.
2. Copy `json.c` from `0x1B`, find the layer named `sectors`, and store each number of `data` in `GRID[y][x]`. Everything after that stays the same.
3. The map holds `{"firstgid": 1, "source": "stone.tsj"}` instead of the sizes. Read the named file, parse it with the same JSON module and fill a `tileset_t`.
4. A tile's `animation` array lists `{tileid, duration}` in milliseconds. Add up the durations, take the time modulo that sum, and walk the list until the time is used up. Remember that `tileid` starts at 0.
5. For each cell, build a 4-bit number from its neighbors: 1 if the north cell is the same terrain, 2 for east, 4 for south, 8 for west. Use that number, 0 to 15, as the index of the tile.
6. Keep two grids and call the drawing loop twice. Tiles in the top grid need transparent pixels, and GID 0 lets the lower layer show.
7. Divide the object position by the map's tile size, multiply by the size on screen, and draw a circle there.
8. Call `SetTextureFilter(tex, TEXTURE_FILTER_BILINEAR)` and draw at twice the size. Edges turn soft, and a thin line of the neighbor tile appears at some borders. `TEXTURE_FILTER_POINT` keeps hard pixels.

## What you learned

- Tile data is a GID stream plus a tileset image and metadata.
- GIDs encode a tile number and three flip flags in the top bits, and `firstgid` says where each tileset's numbers begin.
- Slicing uses margin, spacing, columns and the row wrap.
- Flips are drawn with a negative source width or height and an unchanged corner.
- The diagonal flag is a transpose; with H and V it gives all eight orientations.
- Empty tiles are GID 0 and draw nothing.
- The map renderer is a loop of source rectangle to destination cell.

## Next

[Lesson 0x61 - Map Loader](chapter-0x61-map-loader.md): the full Tiled schema - layers, objects and properties - into engine data.
