# Lesson 0xA2 - Enemy Sheet

> **Before you start:** [Lesson 0xA1 - Tiles](chapter-0xA1-tiles.md)
>
> **Goal:** an enemy that moves. Eight drawings of an imp lie in one sheet; two tags name the frames for standing and walking; and the time decides which frame is shown.
>
> **Files:** [`lessons/0xA2-enemy-sheet/`](../lessons/0xA2-enemy-sheet/)

Controls: `1` idle, `2` walk, `Esc` quit.

By the end you will be able to explain how still pictures become movement, how a frame number becomes a rectangle, what an animation tag is, and how Aseprite exports a sheet together with a description of it.

## What you need

- Lesson `0xA1` (tiles) finished
- Lesson `0x73` (sprite sheets), where `sheet.c` was written
- `clang-format` for the format check

## A flip book

Draw a figure on the corner of every page of a notebook, each a little different, and let the pages run past your thumb: it walks. A **sprite sheet** is the same book with all pages laid out side by side.

`assets/imp.png` has 4 columns and 2 rows of 256 x 256 pixels, 1024 x 512 in total:

| frame 0 | frame 1 | frame 2 | frame 3 |
| --- | --- | --- | --- |
| idle: high | a little lower | low | a little lower |
| **frame 4** | **frame 5** | **frame 6** | **frame 7** |
| walk: left foot up | both down | right foot up | both down |

Frames are counted from 0. Frame 5 lies in column `5 % 4 = 1` and row `5 / 4 = 1`, so its rectangle starts at (256, 256). There is no margin here: the drawings keep away from the edges by themselves.

## Tags

"Frames 4 to 7, 8 per second, again and again" is a sentence worth a name. A **tag** is that name with its numbers:

```c
typedef struct {
  char name[TAG_NAME]; // Tag name.
  int first;           // First frame.
  int count;           // Frames.
  float fps;           // Frames per second.
  bool loop;           // Repeat or stop at the end.
} tag_t;
```

| Tag | first | count | fps | one round takes |
| --- | --- | --- | --- | --- |
| idle | 0 | 4 | 5 | 0.8 s |
| walk | 4 | 4 | 8 | 0.5 s |

The game says "walk" and never "4 to 7". If the artist adds two frames, only the tag changes.

## Time chooses the frame

```c
return t->first + wrap_frame(t, (int)(time * t->fps));
```

After 0.7 seconds of walking: `0.7 * 8 = 5.6`, cut to 5. The walk has only 4 frames, so `5 % 4 = 1`, and the picture is `4 + 1 = 5`. No counter has to be moved forward and no frame can be missed: the same time always gives the same picture, on a fast and on a slow computer.

## Sheet and description from one export

The imp is drawn in `assets/imp.aseprite` as 8 frames with two tags. The export writes both the picture and a text file:

The art is finished and lies in `assets/`, so you do not need Aseprite to run the lesson. With Aseprite installed, `make art` draws it again:

```sh
make art
```

`-b` means batch: Aseprite works without opening a window. On another system give the path yourself: `make art ASEPRITE=aseprite`.

Behind it is this command:

```sh
aseprite -b assets/imp.aseprite --sheet assets/imp.png \
  --sheet-columns 4 --data assets/imp.json --format json-array --list-tags
```

`imp.json` describes every frame, and at the end the tags:

```
"frameTags": [
 { "name": "idle", "from": 0, "to": 3, "direction": "forward", "color": "#000000ff" },
 { "name": "walk", "from": 4, "to": 7, "direction": "forward", "color": "#000000ff" }
]
```

The code in `init_sheet` holds the same numbers, written by hand. Two copies can drift apart, so the test compares them. JSON counts "from 4 to 7", the code "first 4, count 4": `7 - 4 + 1 = 4`.

## New words

| Word | Meaning |
| --- | --- |
| sprite | a picture of a figure or thing in the game |
| sprite sheet | one image with all frames of a sprite |
| frame | one drawing of an animation |
| tag | a named range of frames with a speed |
| fps | frames per second |
| loop | start again after the last frame |
| JSON | a text format for data, readable by people and programs |

## The code

```
assets/
  kengine.gpl   <- the palette from 0xA0
  pix.lua       <- drawing helpers from 0xA1
  imp.lua       <- draws the imp
  imp.aseprite  <- 8 frames, 2 tags
  imp.png       <- the sheet the game loads
  imp.json      <- frames and tags, written by Aseprite
src/
  main.c        <- entry point
  game.c        <- plays a tag
  game.h
  sheet.c       <- frames, tags, time (from 0x73)
  sheet.h
tests/
  sheet_test.c  <- rectangles, timing, the image and the JSON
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
#include "raylib.h"
#include "sheet.h"

// assets/imp.png: 4 columns of 256x256 frames, 8 frames.
static sheet_t sh;
// The sheet image.
static Texture2D tex;
// The tag being played and the seconds since it started.
static int tag;
static float seconds;

/**
 * @brief Play a tag from its first frame
 *
 * @param name tag name
 * @return none
 */
static void play(const char *name) {
  tag = sheet_find(&sh, name);
  seconds = 0.0f;
}

/**
 * @brief Choose a tag and let time pass
 *
 * @param none
 * @return none
 */
static void update(void) {
  seconds += GetFrameTime();
  if (IsKeyPressed(KEY_ONE))
    play("idle");
  if (IsKeyPressed(KEY_TWO))
    play("walk");
}

/**
 * @brief Draw the whole sheet at a third of its size, the current frame framed
 *
 * @param frame frame number
 * @return none
 */
static void draw_sheet(int frame) {
  Rectangle r = sheet_rect(&sh, frame);
  DrawTextureEx(tex, (Vector2){20, 100}, 0.0f, 1.0f / 3.0f, WHITE);
  DrawRectangleLines(20 + (int)r.x / 3, 100 + (int)r.y / 3, 85, 85, MAROON);
}

/**
 * @brief Draw the current frame at full size
 *
 * @param frame frame number
 * @return none
 */
static void draw_enemy(int frame) {
  DrawTextureRec(tex, sheet_rect(&sh, frame), (Vector2){460, 90}, WHITE);
  DrawText(TextFormat("%s   frame %d", sh.tags[tag].name, frame), 500, 350, 20,
           DARKGRAY);
}

/**
 * @brief Draw one frame
 *
 * @param none
 * @return none
 */
static void draw(void) {
  int frame = sheet_frame(&sh, tag, seconds);
  BeginDrawing();
  ClearBackground(RAYWHITE);
  draw_sheet(frame), draw_enemy(frame);
  DrawText("Enemy Sheet   1 idle   2 walk", 20, 30, 30, MAROON);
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
 * @brief Describe the sheet with the numbers in assets/imp.json
 *
 * @param none
 * @return none
 */
static void init_sheet(void) {
  sheet_init(&sh, 256, 256, 4, 8);
  sheet_add_tag(&sh, "idle", 0, 4, 5.0f, true);
  sheet_add_tag(&sh, "walk", 4, 4, 8.0f, true);
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0xA2: Enemy Sheet");
  tex = LoadTexture("assets/imp.png");
  init_sheet(), SetTargetFPS(60);
  loop();
  UnloadTexture(tex), CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0xA2-enemy-sheet
make run
```

On the right the imp breathes. Press `2`, and it walks on the spot. On the left you see the whole sheet at a third of its size; the frame around the current drawing jumps along.

## Line by line

### `sheet_init`

Stores cell size, columns and number of frames. Zero columns become one, because `frame % 0` would stop the program.

### `set_tag`, `in_sheet` and `sheet_add_tag`

`snprintf` copies the name and cuts it at 15 letters. `in_sheet` asks whether the frames exist: with 8 frames, a tag of 4 frames starting at 6 would need frames 6 to 9, and `4 <= 8 - 6` is false. Such a tag, an empty one, and a fifth one are refused with -1, because the array has four places. Otherwise the answer is the number of the tag.

### `sheet_rect`

Remainder is the column, quotient is the row, both times 256. A frame that does not exist gives an empty rectangle.

### `sheet_find`

Compares the names one by one with `strcmp`. The demo does this when a key is pressed, not in every frame of the game.

### `wrap_frame`

With `loop`, the remainder starts the round again. Without it, the last frame stays: a fallen enemy does not get up.

### `sheet_frame`

Checks the tag, multiplies time by speed, cuts, wraps, and adds the first frame. A negative time counts as 0.

### `play`

Changes the tag and sets the clock to 0. Without the reset the walk would begin in the middle of a step.

### `draw_sheet` and `draw_enemy`

The small sheet is drawn at one third, so all positions are divided by 3 as well. The large imp is `DrawTextureRec` with the rectangle of the current frame.

## Under the hood

- **Speed of the picture and of the game.** The game draws 60 pictures per second, the imp changes 8 times. Each drawing is shown 7 or 8 times in a row.
- **Pixels per second.** If a walking imp moves too fast for its steps, the feet slide. Match the speed to the length of a step.
- **Large numbers in a `float`.** After a day, `time` has lost so much precision that animations stutter. Reset the clock with each tag, as here.
- **256 pixels for a small imp?** In a first-person game the enemy stands right in front of you and fills half the screen.
- **One angle.** The imp always looks at you. Seen from the side or from behind it needs more rows of frames.

## Testing

`make test` runs `tests/sheet_test.c`:

- tags are found by name, and an empty tag or one that runs past the last frame is refused
- frame 5 starts at (256, 256), and frame 8 does not exist
- nine steps of an eighth of a second show 4, 5, 6, 7, 4, 5, 6, 7, 4
- a tag that does not loop stays on its last frame
- the PNG is 1024 x 512, and each of the eight frames contains more than 10,000 solid pixels, so none is empty
- the frame ranges in `imp.json` are the ones in the code

## Common mistakes

- **Writing frame numbers into the game.** One new drawing, and every number is wrong.
- **Counting frames instead of time.** On a 120 Hz screen the imp runs twice as fast.
- **Forgetting `first`.** The walk then shows the idle frames.
- **Figures of different height on the ground line.** The imp hops. Keep the feet at the same row in every frame.
- **Trimming on export.** Aseprite can cut empty borders. Then the cells are no longer equal, and this code finds the wrong place.

## Checkpoint

Before moving on, check that you can say yes to each line:

- `idle` shows frames 0 to 3 and `walk` 4 to 7, as printed under the imp.
- The frame on the small sheet always surrounds the drawing you see on the right.
- Change the walk in `init_sheet` to 16 fps: the imp hurries. Change it back.
- `make test` prints no assertion message.

## Exercises

1. Compute the frame after 1.3 seconds of idle.
2. Add a tag that plays once.
3. Change the color of the horns.
4. Draw a third row for dying.
5. Play forward and back.
6. Let the imp walk across the screen.
7. Use the frame durations of Aseprite.
8. Read the tags from the JSON file.

## Answers

1. `1.3 * 5 = 6.5`, cut to 6, `6 % 4 = 2`, plus 0: frame 2.
2. Tag `hit`, frames 4 to 5, 10 fps, `loop` false. After 0.2 seconds it stands still.
3. In `imp.lua`, set `HORN = rgb(3, 0, 0)` and run `make art`.
4. Three more drawings, `--sheet-columns 4` gives a third row, and `sheet_init(&sh, 256, 256, 4, 11)`. The image is then 768 high.
5. For 4 frames there are 6 steps: 0 1 2 3 2 1. With `k = n % 6`, the frame is `k < 4 ? k : 6 - k`. Aseprite calls this "ping-pong".
6. Move x by `60 * dt` and draw there. Mirror it with a negative width when it turns around, as in `0xA1`.
7. `imp.json` has a `duration` for each frame: 200 and 125 milliseconds, the same as 5 and 8 fps. With different times per frame, subtract them one after the other until the rest is smaller than the next one.
8. Use the reader from `0x1B`: take the array `frameTags` and call `sheet_add_tag` for each entry with `to - from + 1` frames.

## What you learned

- Movement is a quick series of still pictures.
- A frame number becomes a rectangle with a remainder and a quotient.
- Tags give frame ranges a name, a speed and an end.
- The frame is computed from the time, so the speed of the computer does not matter.
- Aseprite exports picture and description together, and a test keeps the code in step.

## Next

[Lesson 0xA3 - Weapons](chapter-0xA3-weapons.md): a shotgun whose picture follows its cooldown.
