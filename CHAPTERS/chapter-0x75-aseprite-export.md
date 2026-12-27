# Lesson 0x75 - Aseprite Export

> **Before you start:** [Lesson 0x74 - Palette Swap Sprites](chapter-0x74-palette-swap-sprites.md)
>
> **Goal:** consume the art tool's output. Parse Aseprite's JSON export - per-frame rectangles and durations, tag ranges with playback direction, sheet size - and animate a texture from it with duration-accurate frame timing. The reader and the time mapping are tested.
>
> **Files:** [`lessons/0x75-aseprite-export/`](../lessons/0x75-aseprite-export/)

Controls: `1`/`2` choose the tag, `Esc` exits.

By the end you will be able to explain Aseprite's export format, why per-frame durations beat fps, how forward/reverse/ping-pong map time to frames, and how the engine side stays decoupled from the tool.

## What you need

- Lessons `0x1A` (Aseprite basics), `0x73` (sprite sheets) and `0x1B` (JSON) finished
- `clang-format` for the format check

## The pipeline

```
Aseprite source (.aseprite)
   | export
   v
sheet.png + sheet.json
   | load
   v
engine: frames, durations, tags -> animation
```

The art tool owns the pixels and the authoring; the engine owns playback. The **JSON is the contract** between them, which is why parsing it exactly - and validating it - matters.

## The JSON shape

Aseprite's array export:

```json
{
  "frames": [
    { "frame": {"x":0,"y":0,"w":32,"h":32}, "duration": 100 }
  ],
  "meta": {
    "size": {"w": 128, "h": 64},
    "frameTags": [
      { "name": "walk", "from": 0, "to": 3, "direction": "forward" }
    ]
  }
}
```

- `frames` is an array of objects, each with a source rectangle and a **duration in milliseconds**.
- `meta.size` is the sheet dimensions.
- `meta.frameTags` names frame ranges and their direction.

There is also a "hash" export, in which `frames` is an object with one member per frame, named after its file. `json_at` walks the members of an object in the same way as the items of an array, so the reader handles both.

## Why durations, not fps

An artist times each frame individually - a slow wind-up, a fast strike, a hold. A single fps cannot express that. So the reader keeps `duration` per frame (converted to seconds), and playback accumulates durations.

```c
double ms = json_number(json_get(j, o, "duration"), DEFAULT_MS);
f->duration = (float)(ms > 0.0 ? ms : DEFAULT_MS) / 1000.0f;
```

The default of 100 ms matches Aseprite's default frame time. It also replaces a duration of 0 or less, which would make a frame that is never shown.

## Time to frame

A tag is played as a list of **steps**. For the frames 0, 1 and 2 the lists are:

| Direction | Steps in one cycle |
| --- | --- |
| forward | 0 1 2 |
| reverse | 2 1 0 |
| ping-pong | 0 1 2 1 |

Ping-pong does not repeat the ends. After `0 1 2 1` the next cycle begins with 0 again, so you see `0 1 2 1 0 1 2 1`. With n frames a cycle has `2 * n - 2` steps, here 4. One function turns a step number into a frame:

```c
int i = k < n ? k : 2 * n - 2 - k;
return t->dir == ASE_REVERSE ? t->to - i : t->from + i;
```

Step 3 of the ping-pong gives `2 * 3 - 2 - 3 = 1`, the frame on the way back.

Finding the frame for a time takes two moves:

1. **Fold the time** into one cycle: `fmodf(time, cycle_time(s, t))`.
2. **Walk the steps**, taking away each duration until what is left is smaller than the next one.

```c
while (k < last && left >= s->frames[step_frame(t, k)].duration)
  left -= s->frames[step_frame(t, k++)].duration;
```

A worked example: durations 0.1, 0.1, 0.2 and 0.1 seconds, forward, at 0.25 seconds. Take away 0.1, 0.15 is left. Take away 0.1, 0.05 is left. Frame 2 lasts 0.2, more than what is left, so frame 2 is showing.

The walk stops at the last step even when rounding leaves a tiny rest. An invalid tag index returns frame 0.

## Checking the file

A file from another program can contain anything, so nothing is used before it is checked:

- a frame without a rectangle gets an empty one and draws nothing. It keeps its place, because the tags count frames by position,
- a tag is kept only when `0 <= from <= to < count`,
- a tag without a name, or with a name of 16 letters or more, keeps an empty name and still plays,
- a missing or unknown direction means forward. Newer versions of Aseprite also write `pingpong_reverse`, which plays here as an ordinary ping-pong.

## The engine side

- `json.c` (`0x1B`) parses the text.
- `textfile.c` (`0x12`) reads the file.
- `aseprite.c` turns the document into `ase_frame_t` and `ase_tag_t` arrays.
- `game.c` generates the matching atlas in code and draws `frames[ase_frame_at(...)].rect`.

The rectangle comes from the JSON, so the engine does not assume a grid - unlike `0x73`'s cell model. That is Aseprite's flexibility: frames may be any size and position in the sheet.

## New words

| Word | Meaning |
| --- | --- |
| export | files the art tool produces for the engine |
| metadata | the JSON describing frames and tags |
| frame duration | milliseconds one frame stays |
| tag | a named range with a direction |
| forward / reverse / ping-pong | playback directions |
| cycle | all steps of a tag, played once |
| step | one position in a cycle |
| atlas | the packed sheet image |
| pivot | anchor point (not in this export) |
| slice | named region in Aseprite |

## The code

```
src/
  main.c      <- entry point
  game.c      <- atlas and animation
  game.h
  aseprite.c  <- JSON to frames and tags, time to frame
  aseprite.h
  json.c      <- JSON parser, reused from 0x1B
  json.h
  textfile.c  <- file reading, reused from 0x12
  textfile.h
assets/
  blob.json   <- exported metadata
tests/
  aseprite_test.c <- load, data, directions, tags, odd files, hash
```

`json.c/.h` and `textfile.c/.h` are the same modules as Lessons `0x1B` and `0x12` and are not repeated here.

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
// src/aseprite.h
#ifndef ASEPRITE_H
#define ASEPRITE_H

#include "raylib.h"
#include <stdbool.h>

// Maximum frames and tags.
#define ASE_MAX 64
#define ASE_TAGS 8
// Maximum tag name including the terminator.
#define ASE_NAME 16

/**
 * @brief Directions Aseprite tags can play.
 */
typedef enum {
  ASE_FORWARD,  // 0 to n.
  ASE_REVERSE,  // n to 0.
  ASE_PINGPONG, // 0 to n and back, the end frames play once.
} ase_dir_t;

/**
 * @brief One exported frame.
 */
typedef struct {
  Rectangle rect; // Source rectangle in the sheet.
  float duration; // Seconds.
} ase_frame_t;

/**
 * @brief One exported tag.
 */
typedef struct {
  char name[ASE_NAME]; // Tag name.
  int from, to;        // Frame range.
  ase_dir_t dir;       // Playback direction.
} ase_tag_t;

/**
 * @brief Everything read from one export.
 */
typedef struct {
  ase_frame_t frames[ASE_MAX]; // Frames.
  int count;                   // Frames read.
  ase_tag_t tags[ASE_TAGS];    // Tags.
  int tag_count;               // Tags read.
  int width, height;           // Sheet size.
} ase_sheet_t;

/**
 * @brief Parse an Aseprite JSON export.
 *
 * Reads "frames" as an array or as an object keyed by file name, with
 * per-frame durations, and meta.frameTags. Tags outside the frames are skipped.
 *
 * @param s sheet.
 * @param json text.
 * @return true when at least one frame was read.
 */
bool ase_load(ase_sheet_t *s, const char *json);

/**
 * @brief Frame shown by a tag at a time, honoring per-frame durations.
 *
 * @param s sheet.
 * @param tag tag index.
 * @param time seconds since the tag started.
 * @return absolute frame index.
 */
int ase_frame_at(const ase_sheet_t *s, int tag, float time);

#endif // ASEPRITE_H
```

```c
// src/aseprite.c
#include "aseprite.h"
#include "json.h"
#include <math.h>
#include <string.h>

// Milliseconds a frame shows when the file does not say.
#define DEFAULT_MS 100.0
// Largest whole number accepted from the file.
#define WHOLE_MAX 1000000.0

/**
 * @brief Read a whole number that is safe to store in an int
 *
 * @param v node, or NULL
 * @return the number, -1 when missing, negative or too large
 */
static int whole(const json_node_t *v) {
  double n = json_number(v, -1.0);
  return n >= 0.0 && n <= WHOLE_MAX ? (int)n : -1;
}

/**
 * @brief Read one number of a rectangle
 *
 * @param j document
 * @param f frame object, or NULL
 * @param key member name
 * @return the number, 0 when missing
 */
static float side(const json_t *j, const json_node_t *f, const char *key) {
  int n = whole(json_get(j, f, key));
  return n > 0 ? (float)n : 0.0f;
}

/**
 * @brief Read the source rectangle of a frame
 *
 * @param j document
 * @param o frame entry
 * @return rectangle, empty when missing
 */
static Rectangle read_rect(const json_t *j, const json_node_t *o) {
  const json_node_t *f = json_get(j, o, "frame");
  return (Rectangle){side(j, f, "x"), side(j, f, "y"), side(j, f, "w"),
                     side(j, f, "h")};
}

/**
 * @brief Append one frame
 *
 * @param s sheet
 * @param j document
 * @param o frame entry
 * @return none
 */
static void read_frame(ase_sheet_t *s, const json_t *j, const json_node_t *o) {
  if (s->count >= ASE_MAX)
    return;
  ase_frame_t *f = &s->frames[s->count++];
  double ms = json_number(json_get(j, o, "duration"), DEFAULT_MS);
  f->rect = read_rect(j, o);
  f->duration = (float)(ms > 0.0 ? ms : DEFAULT_MS) / 1000.0f;
}

/**
 * @brief Playback direction from its name
 *
 * @param dir name in the file
 * @return direction, forward when unknown
 */
static ase_dir_t direction_of(const char *dir) {
  if (strcmp(dir, "reverse") == 0)
    return ASE_REVERSE;
  if (strncmp(dir, "pingpong", 8) == 0)
    return ASE_PINGPONG;
  return ASE_FORWARD;
}

/**
 * @brief Read the playback direction of a tag
 *
 * @param j document
 * @param o tag entry
 * @return direction, forward when missing
 */
static ase_dir_t read_dir(const json_t *j, const json_node_t *o) {
  char dir[32] = "";
  json_string(json_get(j, o, "direction"), dir, sizeof(dir));
  return direction_of(dir);
}

/**
 * @brief Read one tag, every missing field gets a safe value
 *
 * @param j document
 * @param o tag entry
 * @return tag
 */
static ase_tag_t tag_from(const json_t *j, const json_node_t *o) {
  ase_tag_t t = {"", whole(json_get(j, o, "from")), whole(json_get(j, o, "to")),
                 read_dir(j, o)};
  json_string(json_get(j, o, "name"), t.name, ASE_NAME);
  return t;
}

/**
 * @brief Append one tag when its range lies inside the sheet
 *
 * @param s sheet, its frames already read
 * @param j document
 * @param o tag entry
 * @return none
 */
static void read_tag(ase_sheet_t *s, const json_t *j, const json_node_t *o) {
  ase_tag_t t = tag_from(j, o);
  if (s->tag_count >= ASE_TAGS || t.from < 0 || t.to < t.from ||
      t.to >= s->count)
    return;
  s->tags[s->tag_count++] = t;
}

/**
 * @brief Read the sheet size
 *
 * @param s sheet
 * @param j document
 * @param meta meta object, or NULL
 * @return none
 */
static void read_size(ase_sheet_t *s, const json_t *j,
                      const json_node_t *meta) {
  const json_node_t *size = json_get(j, meta, "size");
  s->width = (int)side(j, size, "w");
  s->height = (int)side(j, size, "h");
}

/**
 * @brief Read every frame, from an array or from an object keyed by file name
 *
 * @param s sheet
 * @param j document
 * @param root document root
 * @return none
 */
static void read_frames(ase_sheet_t *s, const json_t *j,
                        const json_node_t *root) {
  const json_node_t *frames = json_get(j, root, "frames");
  for (int i = 0; i < json_child_count(j, frames) && i < ASE_MAX; ++i)
    read_frame(s, j, json_at(j, frames, i));
}

/**
 * @brief Read every tag
 *
 * @param s sheet, its frames already read
 * @param j document
 * @param meta meta object, or NULL
 * @return none
 */
static void read_tags(ase_sheet_t *s, const json_t *j,
                      const json_node_t *meta) {
  const json_node_t *tags = json_get(j, meta, "frameTags");
  for (int i = 0; i < json_child_count(j, tags); ++i)
    read_tag(s, j, json_at(j, tags, i));
}

/**
 * @brief Read every part, frames before the tags that refer to them
 *
 * @param s sheet
 * @param j document
 * @return none
 */
static void read_all(ase_sheet_t *s, const json_t *j) {
  const json_node_t *root = json_root(j), *meta = json_get(j, root, "meta");
  read_size(s, j, meta);
  read_frames(s, j, root);
  read_tags(s, j, meta);
}

bool ase_load(ase_sheet_t *s, const char *json) {
  static json_t doc;
  memset(s, 0, sizeof(*s));
  if (json_parse(&doc, json))
    read_all(s, &doc);
  return s->count > 0;
}

/**
 * @brief Steps in one cycle of a tag
 *
 * @param t tag
 * @return frame count, or both ways without repeating the ends for ping-pong
 */
static int step_count(const ase_tag_t *t) {
  int n = t->to - t->from + 1;
  return t->dir == ASE_PINGPONG && n > 2 ? 2 * n - 2 : n;
}

/**
 * @brief Frame shown at one step of the cycle
 *
 * @param t tag
 * @param k step, from 0
 * @return frame index
 */
static int step_frame(const ase_tag_t *t, int k) {
  int n = t->to - t->from + 1;
  int i = k < n ? k : 2 * n - 2 - k;
  return t->dir == ASE_REVERSE ? t->to - i : t->from + i;
}

/**
 * @brief Seconds in one cycle of a tag
 *
 * @param s sheet
 * @param t tag
 * @return sum of the durations of all steps
 */
static float cycle_time(const ase_sheet_t *s, const ase_tag_t *t) {
  float sum = 0.0f;
  for (int k = 0; k < step_count(t); ++k)
    sum += s->frames[step_frame(t, k)].duration;
  return sum;
}

/**
 * @brief Walk the steps of a cycle until the time is used up
 *
 * @param s sheet
 * @param t tag
 * @param left seconds into the cycle
 * @return frame index
 */
static int walk(const ase_sheet_t *s, const ase_tag_t *t, float left) {
  int k = 0, last = step_count(t) - 1;
  while (k < last && left >= s->frames[step_frame(t, k)].duration)
    left -= s->frames[step_frame(t, k++)].duration;
  return step_frame(t, k);
}

int ase_frame_at(const ase_sheet_t *s, int tag, float time) {
  if (tag < 0 || tag >= s->tag_count)
    return 0;
  const ase_tag_t *t = &s->tags[tag];
  return walk(s, t, fmodf(time, cycle_time(s, t)));
}
```

```c
// src/game.c
#include "game.h"
#include "aseprite.h"
#include "textfile.h"
#include "raylib.h"

// Atlas layout: 8 frames of 32x32 in 4 columns.
#define FRAME 32
#define COLUMNS 4
#define FRAMES 8

// Metadata file and its buffer.
#define META_PATH "assets/blob.json"
#define TEXT_MAX 8192

// Sheet metadata and texture.
static ase_sheet_t sheet;
static Texture2D tex;
static char text[TEXT_MAX];
// Current tag and time.
static int tag;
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
 * @brief Read the metadata file
 *
 * @param none
 * @return none
 */
static void load_meta(void) {
  if (file_read(META_PATH, text, sizeof(text)) < 0)
    return;
  ase_load(&sheet, text);
}

/**
 * @brief Draw the current frame large
 *
 * @param none
 * @return none
 */
static void draw_actor(void) {
  Rectangle src = sheet.frames[ase_frame_at(&sheet, tag, t)].rect;
  Rectangle dst = {300, 80, 160, 160};
  DrawTexturePro(tex, src, dst, (Vector2){0}, 0.0f, WHITE);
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
  DrawText(TextFormat("%d %s %d-%d", i + 1, sheet.tags[i].name,
                      sheet.tags[i].from, sheet.tags[i].to),
           10, 10 + i * 22, 16, i == tag ? MAROON : GRAY);
}

/**
 * @brief Draw the tag list and the frame index
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  for (int i = 0; i < sheet.tag_count; ++i)
    draw_tag(i);
  DrawText(TextFormat("frame %d", ase_frame_at(&sheet, tag, t)), 10, 70, 16,
           DARKGRAY);
  DrawText("1/2: tag   Esc quit", 10, 90, 16, LIGHTGRAY);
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x75: Aseprite");
  load_meta();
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
cd lessons/0x75-aseprite-export
make run
```

Press `1` and `2`: the walk tag cycles four frames at 120 ms; the blink tag ping-pongs two frames at 300 ms, so it lingers.

## Line by line

### `ase_dir_t`, `ase_frame_t`, `ase_tag_t`, `ase_sheet_t`

The export's meaning: a direction enum, a rectangle plus duration, a named range, and the collection with the sheet size. Bounded arrays throughout.

### `read_rect`

The nested `frame` object's four numbers as a `Rectangle`, each read by `side`.

### `whole` and `side`

`whole` reads a number that fits an `int` and is not negative, or gives -1. The check matters: converting a number such as `1e300` to `int` has no defined result in C. `side` turns the -1 into 0.

### `read_frame`

Capacity check, rectangle, duration in seconds with Aseprite's 100 ms default.

### `direction_of`

Compares the name with `reverse` and `pingpong`, otherwise forward. A tag without a direction defaults to forward.

### `read_dir`, `tag_from`, `read_tag`

`tag_from` builds a complete tag from an entry. Every field has a value from the start: an empty name, -1 for a missing number, forward. `read_tag` then keeps it only when the range fits the frames.

### `read_size`

`meta.size`. `json_get` accepts `NULL` and answers `NULL`, so a missing `meta` ends up as size 0.

### `read_frames`, `read_tags`

Walks over the children, array items or object members. The frames come first, since the tags are checked against their number.

### `read_all` and `ase_load`

Clears the sheet, parses, then runs all readers in order. Clearing first means that a failed load leaves an empty sheet and not the remains of the last one. The static document keeps the JSON alive during the load; frames copy what they need.

### `step_count` and `step_frame`

How many steps a cycle has, and which frame each step shows. A ping-pong of one or two frames has no middle to walk back through, so it counts as `n` steps.

### `cycle_time` and `walk`

The sum of all step durations, and the search for the step that is showing.

### `ase_frame_at`

Guard, fold the time, walk.

### The game

Generate the atlas in code and unload the image after the upload (a real project loads the PNG Aseprite wrote), load the JSON metadata, and animate with `ase_frame_at`, drawing the frame's own rectangle.

## Under the hood

- **Two JSON formats.** Aseprite exports `frames` as an array or as a hash keyed by frame name. Both are read here, in file order.
- **Per-frame timing.** Durations capture the artist's intent; an fps is a lossy summary.
- **Tag metadata.** Direction, repeats, and color are tags fields; `repeat` would decide loop versus hold.
- **Pivot points.** Exports can include slices with pivots - the anchor data `0x73` mentioned - not modeled here.
- **The `.aseprite` format itself.** A binary document with layers, frames, tags, palettes (`0x19` sends it to LFS); JSON + PNG is the interchange.
- **Command-line export.** `aseprite -b file.aseprite --sheet out.png --data out.json` makes this reproducible in a build script.
- **Atlas packing.** Aseprite can pack frames tightly, so rectangles are not a grid - which is why the engine must read `frame` rects rather than assume cells.
- **Animation events.** Frame-tagged callbacks (footstep, damage) are a layer on top of the metadata.
- **Robustness.** Files get edited by hand and cut off by full disks. Frames beyond `ASE_MAX` are dropped, tags that need them are skipped, and strange numbers get safe values.

## Testing

`make test` runs `tests/aseprite_test.c` against the real `aseprite.c`:

- frames, tags and sheet size are read from a small export
- frame rectangles and durations (seconds) come through
- forward playback follows durations and wraps
- reverse and ping-pong play their steps, and three frames ping-pong as 0 1 2 1 0 1 2 1
- tags outside the frames are skipped, and missing fields get defaults
- a frame without a rectangle, a huge number and a negative duration are safe
- the hash export reads like the array
- bad JSON and an invalid tag index are safe

The mixed-duration forward test is the important one: with frames of 0.1, 0.1 and 0.2 seconds, `t = 0.25` must land on frame 2 - an fps-only model could not do that.

## Common mistakes

- **Treating durations as seconds.** Aseprite exports milliseconds.
- **Assuming a uniform grid.** Frames can be any rectangle.
- **Ignoring the direction.** Reverse and ping-pong tags play wrong.
- **Playing the end frames of a ping-pong twice.** The animation seems to stick at both ends.
- **Not clamping the tag range to the frame count.**
- **Storing borrowed JSON strings.**
- **Assuming tags exist.** A sheet can have none.
- **Believing the atlas matches the JSON.** Export both together.

## Checkpoint

Before moving on, check that you can say yes to each line:

- `1` shows frames 0 to 3, `2` switches between 4 and 5 more slowly.
- After you change a duration in `assets/blob.json`, the next start plays it with the new timing.
- A tag with `"to": 99` in the file disappears from the list instead of crashing.
- `make test` passes.

## Exercises

1. Play `pingpong_reverse`, which starts at the last frame.
2. Add tag `repeat` (loop versus hold).
3. Read pivot points from slices and anchor the drawing.
4. Fire events at frame boundaries.
5. Pack the JSON and PNG into the asset pack (`0x66`).
6. Build the atlas from a real PNG export.
7. Add a tag selector UI.
8. Validate the JSON against the atlas size (`0x63`).

## Answers

1. Add a direction to the enum. Its steps are those of the ping-pong counted from the other end: `t->to - i`.
2. Read `repeat` with `whole`. When `time` is larger than `repeat * cycle_time`, return the last step.
3. Read `meta.slices`, take `keys[0].pivot`, and pass it, times the drawing scale, as the origin of `DrawTexturePro`.
4. Store the last frame and compare after every update. On a change, look the new frame up in a table of events.
5. Add both files with `pack_add`. Parse the text from memory, and load the picture with `LoadImageFromMemory`.
6. Replace `sheet_image` by `LoadImage("assets/blob.png")` and check `IsImageValid` before the upload.
7. Draw one button per tag and set `tag` and `t` when it is clicked.
8. For each frame check `x + w <= width` and `y + h <= height`, and compare `width` and `height` with the size of the texture.

## What you learned

- Aseprite exports a sheet plus JSON metadata: frame rectangles, durations and tags.
- Durations are per frame and in milliseconds, which fps cannot express.
- Tags carry a direction, and time maps into their cycle by forward, reverse or ping-pong steps.
- Frame lookup walks durations rather than dividing by a rate.
- Every read and index is guarded, and the JSON document must outlive the parse.
- The engine consumes the tool's contract without depending on the tool.

## Next

[Lesson 0x76 - Palette Cycling](chapter-0x76-palette-cycling.md): animating art by rotating palette entries instead of redrawing.
