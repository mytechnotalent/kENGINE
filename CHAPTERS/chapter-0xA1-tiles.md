# Lesson 0xA1 - Tiles

> **Before you start:** [Lesson 0xA0 - Palette](chapter-0xA0-palette.md)
>
> **Goal:** cut a picture into tiles. One PNG from Aseprite holds eight tiles of 128 x 128 pixels; the number of a tile gives its place in the picture, and two bits in that number flip it.
>
> **Files:** [`lessons/0xA1-tiles/`](../lessons/0xA1-tiles/)

Controls: `Left`/`Right` choose a tile, `H` flip across, `V` flip upside down, `Esc` quit.

By the end you will be able to explain why tiles share one picture, what margin and spacing are for, how a tile number becomes a rectangle, how Tiled hides flips in a number, and how a Lua script draws in Aseprite.

## What you need

- Lesson `0xA0` (palette) finished
- Lesson `0x60` (Tiled pipeline), where `tileset.c` was written
- `clang-format` for the format check

## One picture, many tiles

A **tile** is a square picture that repeats: a piece of wall, a floor slab, a door. All tiles of a level lie in one image, the **tileset**. Think of a sheet of stamps. The graphics card likes this: switching from one image to another takes time, and here nothing has to be switched.

Our sheet, `assets/tiles.png`, has 4 columns and 2 rows:

| 1 stone | 2 mossy stone | 3 red brick | 4 floor slab |
| --- | --- | --- | --- |
| **5 door** | **6 metal** | **7 lava** | **8 exit sign** |

## Margin and spacing

Between stamps there is a small gap, so that you do not cut into the neighbor. A tileset has the same: a **margin** of 2 pixels around the sheet and a **spacing** of 1 pixel between tiles. If the graphics card reads a hair too far to the right, it finds empty space and not the edge of the next tile.

## From number to rectangle

Tiles are counted from 1; 0 means "no tile here". Take tile 6:

```
index  = 6 - 1 = 5
column = 5 % 4 = 1          row = 5 / 4 = 1
x = margin + column * (size + spacing) = 2 + 1 * (128 + 1) = 131
y = margin + row    * (size + spacing) = 2 + 1 * (128 + 1) = 131
```

So tile 6 is the square from (131, 131) that is 128 wide and high. In code:

```c
static float tile_axis(int margin, int index, int size, int spacing) {
  return (float)(margin + index * (size + spacing));
}
```

The size of the whole picture follows from the last tile. Tile 8 starts at `2 + 3 * 129 = 389` and ends at 517; with the margin on the right, the image is 519 pixels wide. It is `2 + 129 + 128 + 2 = 261` high.

## Flips hide in the number

A door that opens to the left and one that opens to the right are the same drawing, mirrored. The level editor Tiled stores this inside the number. It has 32 bits; the highest three are switches, and the rest is the tile:

| Bits | Meaning |
| --- | --- |
| `0x80000000` | flip across (left and right change places) |
| `0x40000000` | flip down (top and bottom change places) |
| `0x20000000` | flip along the diagonal |
| `0x1FFFFFFF` | the tile number |

Such a number with switches is called a **GID**, a global tile id. Tile 8 flipped across is `0x80000008`; the demo shows it when you press `H`.

raylib flips a texture when the width or height of the source rectangle is negative. The corner stays where it was; only the sign changes: (131, 131, **-128**, 128).

## Drawing with a script

The tiles were drawn by a program. Aseprite runs scripts in the language Lua, and `assets/tiles.lua` is one: "a rectangle here, bricks there, 90 dark dots". The dots look random, but come from a fixed seed, so the picture is the same each time.

The art is finished and lies in `assets/`, so you do not need Aseprite to run the lesson. With Aseprite installed, `make art` draws it again:

```sh
make art
```

`-b` means batch: Aseprite works without opening a window. On another system give the path yourself: `make art ASEPRITE=aseprite`.

A script is a good start and a poor painter. Open `assets/tiles.aseprite`, improve the bricks by hand and export it as `tiles.png`. The game does not care who drew them, as long as size and palette stay the same.

## New words

| Word | Meaning |
| --- | --- |
| tile | a square picture that can be repeated |
| tileset | one image with many tiles |
| margin | empty border around the whole sheet |
| spacing | empty gap between two tiles |
| GID | a tile number with flip switches in its highest bits |
| mask | a number whose bits choose which bits of another number to keep |
| source rectangle | the part of a texture that is drawn |
| Lua | a small programming language that Aseprite understands |

## The code

```
assets/
  kengine.gpl    <- the palette from 0xA0
  pix.lua        <- drawing helpers: rectangle, oval, triangle, speckle
  tiles.lua      <- draws the tileset
  tiles.aseprite <- the drawing, open it in Aseprite
  tiles.png      <- what the game loads
src/
  main.c         <- entry point
  game.c         <- shows the sheet and one tile
  game.h
  tileset.c      <- number to rectangle, flip bits (from 0x60)
  tileset.h
tests/
  tileset_test.c <- rectangles, flips, and the real image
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
#include "raylib.h"
#include "tileset.h"

// Number of tiles in the image.
#define TILES 8
// Keys of the demo.
#define HELP "Left/Right tile   H flip across   V flip down   Esc quit"

// assets/tiles.png: 4 columns of 128x128 tiles, margin 2, spacing 1.
static const tileset_t TS = {4, 128, 128, 2, 1};
// The tileset image.
static Texture2D tex;
// The chosen tile, with its flip bits.
static unsigned gid = 8;

/**
 * @brief Go to another tile and keep the flips
 *
 * @param step 1 or -1
 * @return none
 */
static void change_tile(int step) {
  int id = (tile_id(gid) - 1 + step + TILES) % TILES + 1;
  gid = (gid & ~TILE_MASK) | (unsigned)id;
}

/**
 * @brief Read the two flip keys: each press turns one bit on or off
 *
 * @param none
 * @return none
 */
static void read_flips(void) {
  if (IsKeyPressed(KEY_H))
    gid ^= TILE_FLIP_H;
  if (IsKeyPressed(KEY_V))
    gid ^= TILE_FLIP_V;
}

/**
 * @brief Read every key
 *
 * @param none
 * @return none
 */
static void update(void) {
  if (IsKeyPressed(KEY_RIGHT))
    change_tile(1);
  if (IsKeyPressed(KEY_LEFT))
    change_tile(-1);
  read_flips();
}

/**
 * @brief Draw the whole image and a frame around the chosen tile
 *
 * @param none
 * @return none
 */
static void draw_sheet(void) {
  Rectangle r = tile_rect(&TS, tile_id(gid));
  DrawTexture(tex, 20, 90, WHITE);
  r.x += 20, r.y += 90;
  DrawRectangleLinesEx(r, 4.0f, YELLOW);
}

/**
 * @brief Draw the chosen tile alone, flipped as asked
 *
 * @param none
 * @return none
 */
static void draw_tile(void) {
  Rectangle to = {590, 90, 160, 160};
  DrawTexturePro(tex, tile_rect_gid(&TS, gid), to, (Vector2){0, 0}, 0.0f,
                 WHITE);
  DrawText(TextFormat("tile %d", tile_id(gid)), 590, 265, 20, DARKGRAY);
  DrawText(TextFormat("gid 0x%08X", gid), 590, 290, 20, DARKGRAY);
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
  DrawText("Tiles", 20, 30, 36, MAROON);
  draw_sheet(), draw_tile();
  DrawText(HELP, 20, 400, 16, GRAY);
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0xA1: Tiles");
  tex = LoadTexture("assets/tiles.png");
  SetTargetFPS(60);
  loop();
  UnloadTexture(tex), CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0xA1-tiles
make run
```

The sheet is on the left, with a yellow frame around the chosen tile. On the right the tile is drawn alone and larger. Start with tile 8, the arrow, and press `H`: it points to the left, and the GID changes to `0x80000008`. `V` turns it upside down; on an arrow to the right that changes only the light edge.

## Line by line

### `tile_id` and the three flip functions

`gid & TILE_MASK` keeps the lower 29 bits: the number. `gid & TILE_FLIP_H` keeps one switch and compares it with 0.

### `tile_local`

A map can use several tilesets. Tiled numbers them one after the other, and `firstgid` is the first number of a set. With a first number of 9, the GID 12 is tile `12 - 9 + 1 = 4` of the second set.

### `tile_rect`

The computation from above. A number of 0 gives an empty rectangle, and drawing it shows nothing.

### `tile_rect_gid`

First the plain rectangle, then a minus sign for each flip. The diagonal switch cannot be expressed by a sign; it needs a rotation, and the caller asks `tile_flip_d` for it.

### `change_tile`

`(id - 1 + step + 8) % 8 + 1` walks through 1 to 8 and around the ends. The `+ 8` keeps the number positive when stepping back from 1. `gid & ~TILE_MASK` keeps the switches: `~` turns every bit around, so this mask covers exactly the other three.

### `read_flips`

`^=` (exclusive or) turns one bit around: on becomes off, off becomes on. The other 31 bits stay.

### `draw_sheet` and `draw_tile`

The rectangle inside the image, moved by (20, 90), is the frame on the screen. `DrawTexturePro` takes the part of the texture and the place on the screen, 160 pixels wide: the tile is enlarged by a quarter.

## Under the hood

- **Bleeding.** When a texture is scaled, the card may read between two pixels. Half a pixel outside the tile it would find the neighbor, and thin lines appear between walls. Spacing hides this; copying the edge pixels outward ("extruding") cures it.
- **Powers of two.** 128 is `2^7`. Such sizes are halved cleanly when smaller versions, mipmaps, are made for far walls.
- **Memory.** 519 x 261 pixels with 4 bytes each are 542 KB on the card. The PNG file has about 8 KB, because large areas repeat.
- **The sheet is data.** `TS` holds five numbers. Another sheet needs other numbers, not other code.

## Testing

`make test` runs `tests/tileset_test.c`:

- tiles 1, 4 and 6 start at (2, 2), (389, 2) and (131, 131)
- tile 0 is empty
- a flip changes one sign and leaves the corner alone
- each switch has its own bit
- the last tile plus the margin ends exactly at the edge of the real PNG
- no pixel inside any of the eight rectangles is transparent, and the gap between tiles 1 and 2 is

The last test would find a sheet with a wrong margin at once: a rectangle would touch the gap.

## Common mistakes

- **Counting from 0.** In Tiled, 0 is "empty" and the first tile is 1.
- **Forgetting the spacing.** The first tile fits, the fourth is 3 pixels off.
- **Using the GID as an index.** With a flip switch it is over two billion.
- **Moving the corner when flipping.** A common wrong version adds the width to x. raylib wants the original corner and a negative size.
- **Smooth filtering for pixel art.** Edges get blurry; the default in raylib, point filtering, is right.

## Checkpoint

Before moving on, check that you can say yes to each line:

- The yellow frame fits each of the eight tiles exactly.
- The arrow with `H` points to the left; the drawing on the sheet does not change.
- Change the spacing in `TS` to 0: the frame drifts away from the tiles to the right. Change it back.
- `make test` prints no assertion message.

## Exercises

1. Compute the rectangle of tile 7.
2. Read `0xC0000003`.
3. Draw a ninth tile.
4. Fill the screen with tile 4.
5. Vary the walls.
6. Animate the lava.
7. Show the diagonal flip.
8. Provoke bleeding.

## Answers

1. Index 6, column 2, row 1: `x = 2 + 2 * 129 = 260`, `y = 131`.
2. `C` is `1100` in binary: both flips are on. The tile is 3, the red brick upside down and mirrored.
3. Make the image 390 high (`261 + 129`), draw in the third row, and set `TILES` to 9. The code for the rectangles does not change.
4. Two loops with steps of 128 and `DrawTextureRec`. 7 x 4 tiles cover 800 x 450.
5. Pick tile 1 or 2 with `(x * 7 + y * 13) % 5 == 0`. The moss looks scattered, and it is the same each time.
6. Draw a second version, and switch between both numbers with `(int)(GetTime() * 2) % 2`.
7. Draw with a rotation of 90 degrees and one more flip. Compare with the same tile in Tiled after pressing `Z`.
8. Set the spacing in the script and in `TS` to 0, use `SetTextureFilter(tex, TEXTURE_FILTER_BILINEAR)`, and enlarge a tile five times. The edges show the neighbor.

## What you learned

- Many tiles share one image and one set of five numbers.
- A tile number becomes a rectangle with a remainder and a division.
- Margin and spacing keep neighbors apart.
- Flips are bits in the number and minus signs in the rectangle.
- Art can be made by a script, repeated at any time, and improved by hand.
- A test can compare the real picture with the numbers in the code.

## Next

[Lesson 0xA2 - Enemy Sheet](chapter-0xA2-enemy-sheet.md): pictures that follow each other fast enough to look alive.
