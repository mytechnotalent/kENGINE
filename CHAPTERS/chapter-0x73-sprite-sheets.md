# Lesson 0x73 - Sprite Sheets

> **Before you start:** [Lesson 0x72 - Pixel Perfect](chapter-0x72-pixel-perfect.md)
>
> **Goal:** give a sprite sheet its metadata. Describe the atlas (cell size, columns, count), add named tags with a frame range, rate and loop mode, and compute the frame showing at any time. The metadata and frame math are tested; the demo animates two tags from a generated atlas.
>
> **Files:** [`lessons/0x73-sprite-sheets/`](../lessons/0x73-sprite-sheets/)

Controls: `1`/`2` choose the tag, `Esc` exits.

By the end you will be able to explain what a sprite sheet descriptor holds, how a tag maps time to a frame, why tags beat hardcoded frame ranges, and how Aseprite's export fits.

## What you need

- Lessons `0x50` (rotation frames) and `0x08` (animation) finished
- `clang-format` for the format check

## The atlas and its metadata

A sprite sheet is an image holding many frames in a grid. The image alone is not enough: the game must know the cell size, how many cells, and which ranges of frames mean what.

```c
typedef struct {
  int frame_w, frame_h; // Cell size.
  int columns;          // Cells per row.
  int count;            // Cells.
  tag_t tags[TAG_MAX];  // Named ranges.
  int tag_count;        // Tags defined.
} sheet_t;

typedef struct {
  char name[TAG_NAME]; // Tag name.
  int first;          // First frame.
  int count;          // Frames.
  float fps;          // Frames per second.
  bool loop;          // Repeat or stop.
} tag_t;
```

A **tag** is an animation: `walk` frames 0-3 at 8 FPS looping, `blink` frames 4-5 at 2 FPS. The artist names them in Aseprite; the engine looks them up by name instead of hardcoding "frames 0 through 3".

## Cell rectangles

Frames are row-major in the atlas:

```c
Rectangle sheet_rect(const sheet_t *s, int frame) {
  if (frame < 0 || frame >= s->count)
    return (Rectangle){0};
  int x = frame % s->columns, y = frame / s->columns;
  return (Rectangle){(float)(x * s->frame_w), (float)(y * s->frame_h),
                     (float)s->frame_w, (float)s->frame_h};
}
```

Out-of-range frames return an empty rectangle so a bad index draws nothing instead of sampling the atlas edge.

## Time to frame

```c
int sheet_frame(const sheet_t *s, int tag, float time) {
  if (tag < 0 || tag >= s->tag_count || s->tags[tag].fps <= 0.0f)
    return 0;
  const tag_t *t = &s->tags[tag];
  return t->first + wrap_frame(t, time > 0.0f ? (int)(time * t->fps) : 0);
}

static int wrap_frame(const tag_t *t, int n) {
  if (t->loop)
    return n % t->count;
  return n < t->count ? n : t->count - 1;
}
```

- `time * fps` counts elapsed frames, truncated. At 8 frames per second and 0.7 seconds that is 5.6, so 5; a looping tag of 4 frames shows `5 % 4`, its second frame.
- A time below 0 counts as 0. In C `-1 % 4` is -1, which would be a frame before the tag.
- **Loop:** wrap with modulo.
- **One-shot:** clamp to the last frame - a hit animation holds its final frame until the state machine changes tag (`0x34`).
- Invalid tags and zero rates return frame 0 rather than dividing.

This is the `anim_t` idea from `0x08`, but sourced from a tag table instead of a struct per animation - the data-driven version.

## Tags are copied

Names live in the metadata, not the JSON text it may have come from:

```c
*t = (tag_t){"", first, count, fps, loop};
snprintf(t->name, TAG_NAME, "%s", name);
```

The same rule as every loaded string in the book: copy, bounded, if the source may not outlive the struct.

## The demo

A generated 4x2 atlas (8 frames of a blinking blob), described with two tags, animated by time, with the atlas shown below and the current cell outlined.

- `walk`: frames 0-3 at 8 FPS, loop.
- `blink`: frames 4-5 at 2 FPS, loop.

Press `1` and `2`: the big sprite changes speed and the highlight moves through the atlas at a different rate.

## New words

| Word | Meaning |
| --- | --- |
| sprite sheet | an atlas of animation frames |
| metadata | data describing the atlas |
| tag | a named frame range with rate and loop mode |
| frame index | absolute cell number |
| loop mode | repeat or hold the last frame |
| fps | frames per second for the tag |
| atlas | the packed image |
| pivot | anchor point within a frame |
| frame event | a callback attached to a frame |
| export pipeline | tool to metadata to engine |

## The code

```
src/
  main.c      <- entry point
  game.c      <- atlas, tags and display
  game.h
  sheet.c     <- tags, cells and time-to-frame
  sheet.h
tests/
  sheet_test.c <- init, tags, rect, frame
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
// src/sheet.h
#ifndef SHEET_H
#define SHEET_H

#include "raylib.h"
#include <stdbool.h>

// Maximum tags and name length.
#define TAG_MAX 4
#define TAG_NAME 16

/**
 * @brief A named range of frames
 */
typedef struct {
  char name[TAG_NAME]; // Tag name.
  int first;           // First frame.
  int count;           // Frames.
  float fps;           // Frames per second.
  bool loop;           // Repeat or stop at the end.
} tag_t;

/**
 * @brief A sprite sheet and its tags
 */
typedef struct {
  int frame_w, frame_h; // Cell size.
  int columns;          // Cells per row.
  int count;            // Cells.
  tag_t tags[TAG_MAX];  // Tags.
  int tag_count;        // Tags defined.
} sheet_t;

/**
 * @brief Describe a sheet
 *
 * @param s sheet
 * @param frame_w cell width
 * @param frame_h cell height
 * @param columns cells per row, at least 1
 * @param count cells
 * @return none
 */
void sheet_init(sheet_t *s, int frame_w, int frame_h, int columns, int count);

/**
 * @brief Add a named tag
 *
 * @param s sheet
 * @param name tag name
 * @param first first frame
 * @param count frames
 * @param fps playback rate
 * @param loop repeat or stop
 * @return tag index, or -1 when full or invalid
 */
int sheet_add_tag(sheet_t *s, const char *name, int first, int count, float fps,
                  bool loop);

/**
 * @brief Source rectangle of one frame
 *
 * @param s sheet
 * @param frame frame index
 * @return rectangle, empty when out of range
 */
Rectangle sheet_rect(const sheet_t *s, int frame);

/**
 * @brief Find a tag by name
 *
 * @param s sheet
 * @param name tag name
 * @return index, or -1
 */
int sheet_find(const sheet_t *s, const char *name);

/**
 * @brief Frame shown by a tag at a time
 *
 * @param s sheet
 * @param tag tag index
 * @param time seconds since the tag started
 * @return absolute frame index
 */
int sheet_frame(const sheet_t *s, int tag, float time);

#endif // SHEET_H
```

```c
// src/sheet.c
#include "sheet.h"
#include <stdio.h>
#include <string.h>

void sheet_init(sheet_t *s, int frame_w, int frame_h, int columns, int count) {
  s->frame_w = frame_w, s->frame_h = frame_h;
  s->columns = columns > 0 ? columns : 1;
  s->count = count;
  s->tag_count = 0;
}

/**
 * @brief Fill one tag, copying the name
 *
 * @param t tag
 * @param name tag name
 * @param first first frame
 * @param count frames
 * @param fps playback rate
 * @param loop repeat or stop
 * @return none
 */
static void set_tag(tag_t *t, const char *name, int first, int count, float fps,
                    bool loop) {
  *t = (tag_t){"", first, count, fps, loop};
  snprintf(t->name, TAG_NAME, "%s", name);
}

/**
 * @brief Whether a frame range lies inside the sheet
 *
 * @param s sheet
 * @param first first frame
 * @param count frames
 * @return true when every frame exists
 */
static bool in_sheet(const sheet_t *s, int first, int count) {
  return first >= 0 && count > 0 && count <= s->count - first;
}

int sheet_add_tag(sheet_t *s, const char *name, int first, int count, float fps,
                  bool loop) {
  if (s->tag_count >= TAG_MAX || name == NULL || !in_sheet(s, first, count))
    return -1;
  set_tag(&s->tags[s->tag_count], name, first, count, fps, loop);
  return s->tag_count++;
}

Rectangle sheet_rect(const sheet_t *s, int frame) {
  if (frame < 0 || frame >= s->count)
    return (Rectangle){0};
  int x = frame % s->columns, y = frame / s->columns;
  return (Rectangle){(float)(x * s->frame_w), (float)(y * s->frame_h),
                     (float)s->frame_w, (float)s->frame_h};
}

int sheet_find(const sheet_t *s, const char *name) {
  for (int i = 0; i < s->tag_count; ++i)
    if (strcmp(s->tags[i].name, name) == 0)
      return i;
  return -1;
}

/**
 * @brief Frame offset within a tag, wrapping or clamping
 *
 * @param t tag
 * @param n elapsed frame count
 * @return offset in 0..count-1
 */
static int wrap_frame(const tag_t *t, int n) {
  if (t->loop)
    return n % t->count;
  return n < t->count ? n : t->count - 1;
}

int sheet_frame(const sheet_t *s, int tag, float time) {
  if (tag < 0 || tag >= s->tag_count || s->tags[tag].fps <= 0.0f)
    return 0;
  const tag_t *t = &s->tags[tag];
  return t->first + wrap_frame(t, time > 0.0f ? (int)(time * t->fps) : 0);
}
```

```c
// src/game.c
#include "game.h"
#include "sheet.h"
#include "raylib.h"

// Sheet layout: 8 frames of 32x32 in 4 columns.
#define FRAME 32
#define COLUMNS 4
#define FRAMES 8

// Sheet metadata.
static sheet_t sheet;
// Sheet texture.
static Texture2D tex;
// Current tag.
static int tag;
// Seconds since the tag started.
static float t;

/**
 * @brief Paint one frame of the atlas
 *
 * @param img image
 * @param i frame index
 * @return none
 */
static void frame_pixels(Image *img, int i) {
  int ox = (i % COLUMNS) * FRAME, oy = (i / COLUMNS) * FRAME;
  ImageDrawCircle(img, ox + 16, oy + 16, 12, (Color){200, 60, 60, 255});
  ImageDrawCircle(img, ox + 16, oy + 14 + i % 3, 5, GOLD);
}

/**
 * @brief Build the atlas image
 *
 * @param none
 * @return image
 */
static Image sheet_image(void) {
  Image img = GenImageColor(COLUMNS * FRAME, FRAMES / COLUMNS * FRAME, BLANK);
  for (int i = 0; i < FRAMES; ++i)
    frame_pixels(&img, i);
  return img;
}

/**
 * @brief Upload the atlas and release the image copy
 *
 * @param none
 * @return none
 */
static void load_texture(void) {
  Image img = sheet_image();
  tex = LoadTextureFromImage(img);
  UnloadImage(img);
}

/**
 * @brief Draw the current frame large
 *
 * @param none
 * @return none
 */
static void draw_actor(void) {
  Rectangle src = sheet_rect(&sheet, sheet_frame(&sheet, tag, t));
  Rectangle dst = {300, 80, 160, 160};
  DrawTexturePro(tex, src, dst, (Vector2){0}, 0.0f, WHITE);
}

/**
 * @brief Draw the atlas with the current cell outlined
 *
 * @param none
 * @return none
 */
static void draw_atlas(void) {
  DrawTextureEx(tex, (Vector2){40, 320}, 0.0f, 2.0f, LIGHTGRAY);
  Rectangle r = sheet_rect(&sheet, sheet_frame(&sheet, tag, t));
  DrawRectangleLinesEx(
      (Rectangle){40 + r.x * 2, 320 + r.y * 2, r.width * 2, r.height * 2}, 2.0f,
      MAROON);
}

/**
 * @brief Draw the tag list and the frame index
 *
 * @param none
 * @return none
 */
/**
 * @brief Draw one tag's line
 *
 * @param i tag index
 * @return none
 */
static void draw_tag(int i) {
  DrawText(TextFormat("%d %s %.0ffps %s", i + 1, sheet.tags[i].name,
                      sheet.tags[i].fps, sheet.tags[i].loop ? "loop" : "once"),
           10, 10 + i * 22, 16, i == tag ? MAROON : GRAY);
}

/**
 * @brief Draw the tag list and the current frame
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  for (int i = 0; i < sheet.tag_count; ++i)
    draw_tag(i);
  DrawText(TextFormat("frame %d", sheet_frame(&sheet, tag, t)), 10, 70, 16,
           DARKGRAY);
}

/**
 * @brief Advance time and read the tag keys
 *
 * @param none
 * @return none
 */
static void update(void) {
  t += GetFrameTime();
  if (IsKeyPressed(KEY_ONE))
    tag = 0, t = 0.0f;
  if (IsKeyPressed(KEY_TWO))
    tag = 1, t = 0.0f;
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
  draw_actor();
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
    update();
    draw();
  }
}

/**
 * @brief Open the window and build the sheet
 *
 * @param none
 * @return none
 */
static void setup(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x73: Sheets");
  sheet_init(&sheet, FRAME, FRAME, COLUMNS, FRAMES);
  sheet_add_tag(&sheet, "walk", 0, 4, 8.0f, true);
  sheet_add_tag(&sheet, "blink", 4, 2, 2.0f, true);
  load_texture();
  SetTargetFPS(60);
}

int game_run(void) {
  setup();
  loop();
  UnloadTexture(tex);
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x73-sprite-sheets
make run
```

Press `1` and `2`: the big sprite changes from a fast walk to a slow blink, and the outline in the atlas jumps to the other row.

## Line by line

### `tag_t` and `sheet_t`

A tag is a named range with timing; the sheet is the grid description plus up to four tags. All fixed-size.

### `sheet_init`

Cell size, at least one column (guarding the modulo), frame count, no tags.

### `set_tag`

Compound literal for the fields, then a bounded copy of the name - the ownership rule.

### `sheet_add_tag`

Validate (capacity, name, range), fill, return the index so callers can store it.

### `in_sheet`

A range is good when it starts at 0 or later, has at least one frame and ends inside the sheet. With 8 frames, a tag of 3 frames starting at 6 would need frames 6, 7 and 8. Frame 8 does not exist: `3 <= 8 - 6` is false, and the tag is refused instead of blinking an empty picture.

### `sheet_rect`

Bounds check, row-major cell, rectangle. Empty for invalid frames.

### `sheet_find`

Linear name search, `-1` missing.

### `wrap_frame`

Loop wraps with `%`; one-shot clamps to the last frame.

### `sheet_frame`

Guard invalid tag and non-positive rate, then `first + offset`.

### The demo

`frame_pixels` draws a blob per cell with a moving eye, `sheet_image` lays them out, and the tags animate it. `load_texture` uploads the image and then calls `UnloadImage`, because the upload makes a copy on the graphics card and the one in main memory is no longer needed. `draw_actor` uses the frame rectangle as the source of a `DrawTexturePro`; `draw_atlas` shows the sheet and outlines the current cell; the HUD lists tag names, rates and loop modes.

## Under the hood

- **Aseprite's JSON export.** It exports `frames` (rectangles, durations) and `meta.frameTags` (name, from, to, direction) - exactly this metadata, richer. The engine's `sheet_t` is the subset we use.
- **Pivots and anchors.** Frames often carry a pivot so sprites align by the feet; add it to the tag or frame data.
- **Frame events.** Footsteps and damage windows attach to specific frames - a table checked when the frame changes (`0x38`).
- **Direction from tags.** Ping-pong and reverse playback are tag fields, handled like `loop`.
- **Texture atlases.** Many sheets in one texture for batching (`0x2E`); the metadata then holds UVs into the atlas.
- **Content pipeline.** Artist edits in Aseprite, exports PNG + JSON, the engine loads both - the split `0x1A` described.
- **Data-driven animation.** Tags let designers retime animations without touching code, the `0x1A`/`0x65` principle applied to animation.

## Testing

`make test` runs `tests/sheet_test.c` against the real `sheet.c`:

- init stores the layout, with columns forced to at least 1
- tags are named and findable, invalid tags refused
- cell rectangles follow the grid and are empty out of range
- looping tags wrap, one-shot tags clamp, and an invalid tag is safe
- tags reaching past the sheet are refused, and a negative time shows the first frame

The wrap-versus-clamp test is the one that pins the loop mode.

## Common mistakes

- **Hardcoding frame ranges** instead of tags.
- **Forgetting the `first` offset** when the tag starts mid-sheet.
- **Not clamping one-shot animations.** They run past the sheet.
- **Dividing by a zero fps.**
- **Storing a borrowed name.**
- **Off-by-one between `count` and last index.**
- **Assuming one row.** The rect math handles rows; the drawing must too.
- **Ignoring pivot data on export.**
- **Passing a new image straight into `LoadTextureFromImage`.** Nobody can unload it afterwards.

## Checkpoint

Before moving on, check that you can say yes to each line:

- `1` moves the outline through the upper row of the atlas, `2` through two cells of the lower row.
- The frame number in the HUD runs from 0 to 3 for `walk` and 4 to 5 for `blink`.
- `make test` passes.

## Exercises

1. Parse an Aseprite JSON export into `sheet_t`.
2. Add a pivot per tag and draw anchored.
3. Add ping-pong playback.
4. Fire a frame event on footsteps.
5. Play two tags blended by weight.
6. Add a direction tag set (walk north, east, ...) from `0x50`.
7. Build an atlas of several sheets and store UVs.
8. Hot-reload the sheet JSON (`0x39`).

## Answers

1. Lesson `0x75` does this.
2. Store a `Vector2 pivot` in `tag_t` and pass it, times the drawing scale, as the origin of `DrawTexturePro`.
3. Use a cycle of `2 * count - 2` steps. For step `k` below `count` show `k`, otherwise `2 * count - 2 - k`.
4. Remember the last frame. When `sheet_frame` returns a different one and it is a footstep frame, play the sound.
5. Draw both frames, the second with an alpha of `weight * 255`. Pictures can only be faded into each other, not mixed like bones.
6. Add one tag per direction, `walk_n`, `walk_e` and so on, and raise `TAG_MAX`. Pick the tag from the direction index of `0x50`.
7. Give each sheet an offset in the big image and add it to the rectangle from `sheet_rect`.
8. Compare the file time every second, load into a second `sheet_t`, and replace the old one when loading worked.

## What you learned

- A sprite sheet needs metadata: cell size, columns, count and tags.
- A tag is a named frame range with a rate and loop mode.
- Frames are row-major cells, and invalid frames are empty.
- Time maps to frames by `time * fps`, wrapped or clamped by loop mode.
- Tags let animation ranges change without code changes, matching Aseprite's export.
- Names must be copied, and every index and rate needs a guard.

## Next

[Lesson 0x74 - Palette Swap Sprites](chapter-0x74-palette-swap-sprites.md): recoloring one sheet into many variants through the palette.
