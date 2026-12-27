# Lesson 0x50 - Rotation Frames

> **Before you start:** [Lesson 0x4F - Color Space](chapter-0x4F-color-space.md)
>
> **Goal:** show a 2D actor from every angle. Compute the rotation frame from the eye's position, mirror the second half of the frames instead of storing them, and map frames to cells of a sprite sheet. The math is tested; the demo draws a 16-frame arrow sheet with 4, 8 or 16 rotations in use.
>
> **Files:** [`lessons/0x50-rotation-frames/`](../lessons/0x50-rotation-frames/)

Controls: `1`/`2`/`3` select 4, 8 or 16 rotations, move the mouse to move the eye, `Esc` exits.

By the end you will be able to explain rotation frames, the angle-to-index math, mirroring, sheet layout, and what the count of rotations costs.

## What you need

- Lesson `0x4F` finished
- `clang-format` for the format check

## What rotation frames are

A 3D object in a 2D game is often drawn as a set of pre-rendered pictures from N angles - DOOM's monsters, each with 8 views per animation frame. The artist draws (or renders) the object from each side, and the game picks the picture matching where the viewer stands.

`0x1F` used them once for a demo; this lesson isolates the selection logic.

```
eye at +y  -> frame 0   the front view (screen y grows down)
eye at +x  -> frame 2   its side (of 8)
eye at -y  -> frame 4   the back view
eye at -x  -> frame 6   the other side
```

Advantages: any look you can draw, cheap to render (one textured quad), consistent with pixel art. Costs: art per angle, and memory grows linearly with rotations.

## Angle to frame

```c
float turn = atan2f(eye.x - at.x, eye.y - at.y) / (2.0f * PI);
int i = (int)roundf(turn * (float)rotations);
return ((i % rotations) + rotations) % rotations;
```

- The vector from the actor to the eye gives the viewing direction.
- `atan2f` returns the angle in radians, correct for all quadrants (`0x29`), in `-pi..pi`. The usual call is `atan2f(y, x)`, which measures from +x. We swap the arguments to measure from +y, so angle 0 is the front view.
- Dividing by `2*pi` gives turns, `-0.5..0.5`.
- Multiplying by the frame count and rounding quantizes to the nearest frame - each frame owns a `360/N`-degree sector centered on its direction.
- The positive modulo wraps negative turns (`0x08`).

With 8 rotations, frame 0 spans angles near +y, frame 1 the next 45 degrees, and so on toward +x - counter-clockwise on screen, because screen y grows down.

Rounding matters: truncation would give sectors of unequal width near zero and a visible jump at the boundary.

Degenerate inputs: `atan2f(0, 0)` is 0, so an eye exactly on the actor gives frame 0; `rotations <= 1` returns 0 without dividing.

## Mirroring

Most sprites are symmetric enough that the left side is the right side flipped. Store frames `0..N/2` and for the rest:

```
stored = N - frame      (8 rotations: 5 -> 3, 6 -> 2, 7 -> 1)
mirror = frame > N/2
```

For 8 rotations that is 5 stored frames instead of 8 - a 37% saving. 5 and 3 are the same picture, mirrored.

Drawing the mirror is a UV flip: a source rectangle with a **negative width**. The position stays the same:

```c
float w = mirror ? -(float)size : (float)size;
return (Rectangle){(float)(cell * size), 0, w, (float)size};
```

raylib treats `x` as the left edge of the cell in both cases and reads the negative sign only as "flip". Adding a cell width to `x` would show the neighbor.

Why frame 0 must be the front: flipping a picture left to right turns the direction `(x, y)` into `(-x, y)`. The front and the back stay where they are, and right becomes left. Measured from the front, angle `a` becomes `-a`, and `-a` is exactly frame `N - k`. Frame 3 points right and up (135 degrees from the front), and flipped it points left and up, which is frame 5. Had we measured from +x, the flip would turn 135 degrees into 45, and the arrow would point the wrong way.

The same negative-extent trick flipped render targets in `0x25` and saved the vertical flip here.

Asymmetric art cannot be mirrored - a character with a gun in one hand needs distinct frames - so engines let each sprite say whether it is mirrorable.

## Sheet layout

Rotation sheets are grids: **rows are rotations**, **columns are animation frames**:

```
          walk1  walk2  walk3
rot 0  [     ][     ][     ]
rot 1  [     ][     ][     ]
...
rot 7  [     ][     ][     ]
```

The source rectangle is `{anim * fw, rotation * fh, fw, fh}` - the same row-major arithmetic as the frames in `0x08` and the glyphs in `0x2E`.

## How many rotations

| Rotations | Smoothness | Memory |
| --- | --- | --- |
| 4 | chunky, 90-degree sectors | 1x |
| 8 | DOOM standard | 2x |
| 16 | smooth turns | 4x |

Memory is `rotations x animations x cell_w x cell_h x 4` bytes. For a 32x32 cell, 8 rotations and 4 animation frames: 8 * 4 * 32 * 32 * 4 = 131 KB per actor. Sixteen rotations doubles it. DOOM's 8 was a memory decision as much as an aesthetic one.

More rotations also mean more art. Mirroring, palette swaps and reuse keep it manageable.

## The demo

A 16-frame arrow sheet is generated: for each frame an angle, a circle and a line in that direction. The actor sits at the center and the mouse is the eye; the selected frame is drawn large, and the whole sheet is drawn at the bottom with the active cell outlined. Press `1`, `2` or `3` to use 4, 8 or 16 of the 16 frames - the large sprite becomes chunkier or smoother, and the mirror flag appears when the eye is on the left.

## New words

| Word | Meaning |
| --- | --- |
| rotation frame | one pre-rendered view of an object |
| eye | the viewer's position |
| sector | the angle range owned by one frame |
| quantization | mapping a continuous angle to a frame |
| mirroring | reusing a frame flipped horizontally |
| stored frame | the frame actually kept in the sheet |
| sheet | grid of frames |
| row-major | rotations by rows, animation by columns |

## The code

```
src/
  main.c      <- entry point
  game.c      <- generated sheet, actor and HUD
  game.h
  rotation.c  <- frame, mirror, stored and sheet rect
  rotation.h
tests/
  rotation_test.c <- cardinals, degenerate, mirror, rect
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
// src/rotation.h
#ifndef ROTATION_H
#define ROTATION_H

#include "raylib.h"
#include <stdbool.h>

/**
 * @brief Index of the rotation frame showing a sprite from an eye
 *
 * Frame 0 means the eye is on the +x side; indices increase with the angle
 * from +x toward +y (clockwise on screen).
 *
 * @param eye viewer position on the map plane
 * @param at sprite position
 * @param rotations number of frames, at least 1
 * @return frame in 0..rotations-1
 */
int rotation_frame(Vector2 eye, Vector2 at, int rotations);

/**
 * @brief Whether a frame is drawn mirrored from its stored half
 *
 * @param frame frame index
 * @param rotations number of frames
 * @return true when the frame uses the mirrored stored frame
 */
bool rotation_mirror(int frame, int rotations);

/**
 * @brief Stored frame for a rotation frame
 *
 * Frames up to half are stored as-is; later frames reuse the earlier ones,
 * mirrored.
 *
 * @param frame frame index
 * @param rotations number of frames
 * @return stored frame index, 0..rotations/2
 */
int rotation_stored(int frame, int rotations);

/**
 * @brief Source rectangle of one cell in a rotation sheet
 *
 * @param rotation rotation frame, the row
 * @param anim animation frame, the column
 * @param fw cell width
 * @param fh cell height
 * @return source rectangle
 */
Rectangle rotation_rect(int rotation, int anim, int fw, int fh);

/**
 * @brief Source rectangle of a stored frame in a one-row sheet
 *
 * @param cell cell index in the sheet
 * @param size cell size in pixels
 * @param mirror flip the picture left to right
 * @return source rectangle, with a negative width when mirrored
 */
Rectangle rotation_source(int cell, int size, bool mirror);

#endif // ROTATION_H
```

```c
// src/rotation.c
#include "rotation.h"
#include "raymath.h"
#include <math.h>

int rotation_frame(Vector2 eye, Vector2 at, int rotations) {
  if (rotations <= 1)
    return 0;
  float turn = atan2f(eye.x - at.x, eye.y - at.y) / (2.0f * PI);
  int i = (int)roundf(turn * (float)rotations);
  return ((i % rotations) + rotations) % rotations;
}

bool rotation_mirror(int frame, int rotations) {
  return rotations > 1 && frame > rotations / 2;
}

int rotation_stored(int frame, int rotations) {
  if (rotations <= 1)
    return 0;
  int half = rotations / 2;
  return frame <= half ? frame : rotations - frame;
}

Rectangle rotation_rect(int rotation, int anim, int fw, int fh) {
  return (Rectangle){(float)(anim * fw), (float)(rotation * fh), (float)fw,
                     (float)fh};
}

Rectangle rotation_source(int cell, int size, bool mirror) {
  float w = mirror ? -(float)size : (float)size;
  return (Rectangle){(float)(cell * size), 0, w, (float)size};
}
```

```c
// src/game.c
#include "game.h"
#include "rotation.h"
#include "raylib.h"
#include "raymath.h"
#include <math.h>

// Frames in the generated sheet.
#define FRAMES 16
// Cell size in pixels.
#define CELL 32
// Size of the actor on screen, three times the cell.
#define SHOWN 96.0f
// The actor's position.
static const Vector2 ACTOR = {400, 225};

// The sprite sheet.
static Texture2D sheet;
// Current rotation frame.
static int frame;
// Rotation frames in use.
static int rotations = 8;

/**
 * @brief Draw one arrow frame into the sheet
 *
 * @param img sheet image
 * @param i frame index
 * @return none
 */
static void draw_frame(Image *img, int i) {
  int x = i * CELL;
  float a = (float)i * (2.0f * PI / (float)FRAMES);
  ImageDrawCircle(img, x + CELL / 2, CELL / 2, 10, MAROON);
  ImageDrawLine(img, x + CELL / 2, CELL / 2,
                x + CELL / 2 + (int)(10.0f * sinf(a)),
                CELL / 2 + (int)(10.0f * cosf(a)), DARKGRAY);
}

/**
 * @brief Build the 16-frame sheet image
 *
 * @param none
 * @return image
 */
static Image sheet_image(void) {
  Image img = GenImageColor(FRAMES * CELL, CELL, BLANK);
  for (int i = 0; i < FRAMES; ++i)
    draw_frame(&img, i);
  return img;
}

/**
 * @brief Load the sheet texture
 *
 * @param none
 * @return texture
 */
static Texture2D load_sheet(void) {
  Image img = sheet_image();
  Texture2D t = LoadTextureFromImage(img);
  UnloadImage(img);
  return t;
}

/**
 * @brief Draw the actor with the current frame, mirrored when needed
 *
 * @param none
 * @return none
 */
static void draw_actor(void) {
  int stored = rotation_stored(frame, rotations) * (FRAMES / rotations);
  bool flip = rotation_mirror(frame, rotations);
  Rectangle dst = {ACTOR.x, ACTOR.y, SHOWN, SHOWN};
  DrawTexturePro(sheet, rotation_source(stored, CELL, flip), dst,
                 (Vector2){SHOWN / 2, SHOWN / 2}, 0.0f, WHITE);
}

/**
 * @brief Draw the whole sheet with the current cell outlined
 *
 * @param none
 * @return none
 */
static void draw_sheet(void) {
  DrawTextureEx(sheet, (Vector2){20, 390}, 0.0f, 1.0f, LIGHTGRAY);
  Rectangle r = {20 + (frame * (FRAMES / rotations)) * CELL, 390, CELL, CELL};
  DrawRectangleLinesEx(r, 2.0f, MAROON);
}

/**
 * @brief Draw the rotation and frame line
 *
 * @param none
 * @return none
 */
static void draw_rot_line(void) {
  const char *mirror = rotation_mirror(frame, rotations) ? "  (mirror)" : "";
  DrawText(TextFormat("rotations %d   frame %d   stored %d%s", rotations, frame,
                      rotation_stored(frame, rotations), mirror),
           10, 10, 20, DARKGRAY);
}

/**
 * @brief Draw the frame values and the hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  Vector2 m = GetMousePosition();
  float a = atan2f(m.x - ACTOR.x, m.y - ACTOR.y) * RAD2DEG;
  draw_rot_line();
  DrawText(TextFormat("angle %.0f deg", a), 10, 40, 16, GRAY);
  DrawText("1/2/3: 4, 8, 16 rotations   Esc quit", 10, 60, 16, GRAY);
}

/**
 * @brief Read the rotation count keys
 *
 * @param none
 * @return none
 */
static void read_rotations(void) {
  if (IsKeyPressed(KEY_ONE))
    rotations = 4;
  if (IsKeyPressed(KEY_TWO))
    rotations = 8;
  if (IsKeyPressed(KEY_THREE))
    rotations = 16;
}

/**
 * @brief Read the mouse and the rotation count keys
 *
 * @param none
 * @return none
 */
static void update(void) {
  read_rotations();
  frame = rotation_frame(GetMousePosition(), ACTOR, rotations);
}

/**
 * @brief Draw the eye line, the actor and the sheet
 *
 * @param none
 * @return none
 */
static void draw_scene(void) {
  DrawLineV(ACTOR, GetMousePosition(), LIGHTGRAY);
  DrawCircleV(ACTOR, 4.0f, DARKGRAY);
  draw_actor();
  draw_sheet();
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
  draw_scene();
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

/**
 * @brief Open the window and load the sheet
 *
 * @param none
 * @return none
 */
static void setup(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x50: Rotation Frames");
  sheet = load_sheet();
  SetTargetFPS(60);
}

int game_run(void) {
  setup();
  loop();
  UnloadTexture(sheet);
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x50-rotation-frames
make run
```

Move the mouse in a circle around the center: the large arrow turns with you and the sheet's outline follows. Press `1` and `3` to see the same actor with 4 and 16 rotations.

## Line by line

### `rotation_frame`

`atan2f` of the eye offset gives the angle; dividing by `2*pi` gives turns; multiplying by the frame count and rounding quantizes; the double modulo wraps negative angles into range. The `rotations <= 1` guard avoids a modulo by zero and a meaningless sector.

### `rotation_mirror`

Only frames strictly past the half are mirrored. `rotations > 1` keeps the odd case sane.

### `rotation_stored`

Up to the half, the frame is its own stored frame; after it, the opposite one (`N - frame`). For 8: 0,1,2,3,4 stored; 5->3, 6->2, 7->1.

### `rotation_rect`

Row-major cell arithmetic: column times width, row times height.

### `draw_frame` and `sheet_image`

The generated sheet: a circle and a line every 22.5 degrees, one per 32-pixel cell. `(sinf(a), cosf(a))` points down for angle 0, toward the viewer - a stand-in for an artist's 16 views.

### `load_sheet`

Image to texture, freeing the CPU image.

### `draw_actor`

Stored frame scaled from the sheet's 16 frames to the active rotation count (`FRAMES / rotations`), mirrored by a negative-width source rectangle when needed, drawn at 3x and centered on `ACTOR`. The fifth argument of `DrawTexturePro` is the origin inside the drawn picture; half its size puts the middle on the actor.

### `rotation_source`

The cell position in a one-row sheet, with a negative width for a mirrored picture.

### `draw_sheet`

The whole sheet, with the active cell outlined - the visual link between the selected frame and the grid.

### `draw_hud`

The numbers: rotation count, frame, stored frame, mirror flag, and the raw angle in degrees - so the quantization is visible.

### `update`

`1`/`2`/`3` change the rotation count, then the frame comes from the mouse. The other order would draw one frame with an index that belongs to the old count. The sheet does not change - only how many of its frames are sampled, which is exactly how an engine switches an actor between low- and high-detail rotation sets.

### `draw_scene`, `draw`, `loop`, `game_run`

The eye line, the actor, the sheet, the HUD, the frame and the loop.

## Under the hood

- **Rotation frames vs models.** A model rotates freely and needs a 3D renderer; frames are pre-baked and draw as a quad. For pixel art the frames win; for smooth modern 3D the model does.
- **Conventions.** Different engines use different frame 0 directions and handiness. What matters is consistency between the art, the math and the mirroring.
- **Mirroring limits.** Asymmetric sprites cannot mirror; the flag belongs in the sprite metadata.
- **Animation times rotation.** The sheet is 2D: `rotation x animation`. The animation player from `0x38` picks the column, this lesson picks the row.
- **Memory math.** `rotations * animations * w * h * 4` bytes per actor. It is why 8 was the classic number and why palette swaps are popular.
- **Hysteresis.** At the boundary between frames, tiny eye movements can flip back and forth; a small dead band or angle smoothing stabilizes it.
- **Lighting per frame.** Artists bake light into each view or tint by sector level (`0x44`).
- **Aseprite export.** Tags per animation, frames per rotation, exported as a sheet with JSON metadata (`0x1A`, `0x38`).
- **Sorting and depth.** Rotated sprites still sort by distance (`0x45`); the frame choice is independent.

## Testing

`make test` runs `tests/rotation_test.c` against the real `rotation.c`:

- cardinal eye positions give frames 0, 2, 4, 6 for 8 rotations and 4 for +x at 16
- one rotation and a zero offset are safe
- the mirror half maps 5->3, 6->2, 7->1 and marks them mirrored, while 0 and 4 do not
- a mirrored stored frame points in the same direction as the frame it replaces, for all eight
- a mirrored source rectangle starts at its own cell
- a sheet rectangle is row-major

The cardinal test pins the angle convention, and the mirror test pins both the stored mapping and the flag.

## Common mistakes

- **atan instead of atan2.** Quadrants collapse (`0x29`).
- **Truncating instead of rounding.** Uneven sectors.
- **Negative modulo uncorrected.** Frames behind the actor index out of range.
- **Mirroring asymmetric art.**
- **Off-by-one in the mirror cutoff.** Frame `N/2` is stored, not mirrored.
- **Wrong sheet row/column order.**
- **Assuming the sheet has exactly the active rotation count.** Scale the index.
- **Moving `x` for a negative source width.** raylib already handles it; the extra cell shows the neighbor picture.
- **Measuring angles from the side.** A left-right flip only matches frame `N - k` when frame 0 is the front or the back.

## Checkpoint

Before moving on, check that you can say yes to each line:

- The big arrow points toward the mouse all the way around, with 4, 8 and 16 rotations.
- The HUD says `mirror` only while the mouse is on the left side.
- You can compute the frame for an eye straight to the right: 90 / 360 * 8 = 2.
- `make test` passes, including the mirror direction test.

## Exercises

1. Add hysteresis so frames do not flicker at boundaries.
2. Animate the actor with `0x38` while rotating.
3. Add a second actor and draw both.
4. Draw only the mirrored half of the sheet and note the memory saving.
5. Load a real Aseprite sheet with rotations and animations.
6. Add a sprite flag that disables mirroring.
7. Compare 4, 8 and 16 rotations by eye and measure the sheet memory.
8. Rotate the eye automatically and record the frame sequence.

## Answers

1. Keep the old frame until the angle is more than half a sector plus 5 degrees away from its center. With 8 rotations that is 27.5 degrees.
2. The player of `0x38` supplies the column and `rotation_stored` the row: `rotation_rect(stored, anim, fw, fh)`.
3. Give each actor its own position and frame. Two actors seen from the same eye usually show different frames.
4. With 16 rotations only cells 0 to 8 are used, 9 of 16. That is 36,864 bytes instead of 65,536 for 32x32 cells.
5. Export with one row per rotation and load the PNG. Check that row 0 is the front view, or the mirroring is wrong.
6. Store a `bool mirror_ok`. When it is false, use `frame` directly and draw all eight views.
7. 32 * 32 * 4 = 4,096 bytes per cell: 16 KB for 4 views, 32 KB for 8 and 64 KB for 16.
8. Move the eye with `ACTOR + 100 * (sin(t), cos(t))`. The recorded frames count 0, 1, 2 up to 7 and start again.

## What you learned

- Rotation frames are pre-rendered views selected by the eye's angle.
- `atan2` gives the angle; turns times frame count rounded gives the frame; positive modulo wraps it.
- Rounding centers each frame's sector; the guard handles degenerate counts.
- Mirroring stores half the frames and flips the UVs for the rest.
- Sheets are row-major grids of rotation by animation.
- More rotations mean smoother turns and linearly more memory and art.

## Next

[Lesson 0x51 - Camera Collision](chapter-0x51-camera-collision.md): keeping the camera out of walls - a follow camera with a spring arm.
